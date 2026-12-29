// SPDX-License-Identifier: BSD-3-Clause

/*
 * The database over TCP: each client sends commands, one per line, and gets
 * one line back for each.  One thread for each connection, as in exercise
 * 02; one database, shared by all the threads.
 *
 *     PUT <id> <name>     OK
 *     GET <id>            OK <name>, or NOT_FOUND
 *     DELETE <id>         OK, or NOT_FOUND
 *     COMMIT              OK <count> records, or ERROR <reason>
 *     QUIT                OK bye, and the server closes the connection
 *
 *     ./db_server <port> <file>
 *     nc localhost 5000
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "db.h"

#define BACKLOG		10
#define LINE_LEN	128

/* The database, and the file that COMMIT writes it to. */
static struct database db;
static const char *db_path;

/* The port in `arg`, from 0 to 65535, or -1 if it is not one. */
static int parse_port(const char *arg)
{
	char *end;
	long port = strtol(arg, &end, 10);

	if (*arg == '\0' || *end != '\0' || port < 0 || port > 65535)
		return -1;

	return port;
}

/*
 * A socket that listens on `port`, on the loopback address only: the
 * database has no passwords, so it takes no connections from other
 * machines.  Returns the socket, or -1.
 */
static int listen_tcp(int port)
{
	struct sockaddr_in addr;
	socklen_t len = sizeof(addr);
	int fd, on = 1;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) {
		perror("socket");
		return -1;
	}

	if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) < 0) {
		perror("setsockopt");
		goto fail;
	}

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons(port);

	if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		goto fail;
	}
	if (listen(fd, BACKLOG) < 0) {
		perror("listen");
		goto fail;
	}

	if (getsockname(fd, (struct sockaddr *)&addr, &len) == 0)
		fprintf(stderr, "[server] listening on port %d\n",
			ntohs(addr.sin_port));

	return fd;

fail:
	close(fd);
	return -1;
}

/* Send all `len` bytes at `buf`.  Returns 0, or -1. */
static int send_all(int fd, const char *buf, size_t len)
{
	size_t done = 0;
	ssize_t n;

	while (done < len) {
		n = send(fd, buf + done, len - done, MSG_NOSIGNAL);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		done += n;
	}

	return 0;
}

/* Send one line of reply, formatted as by printf().  Returns 0, or -1. */
static int reply(int fd, const char *format, ...)
{
	char line[LINE_LEN];
	va_list ap;
	int len;

	va_start(ap, format);
	len = vsnprintf(line, sizeof(line), format, ap);
	va_end(ap);

	if (len < 0)
		return -1;
	if (len >= (int)sizeof(line))
		len = sizeof(line) - 1;

	return send_all(fd, line, len);
}

/*
 * Run one command, without its newline, and send the reply.
 * Returns 1 if the connection is to be closed, 0 otherwise.
 */
static int run_command(int fd, const char *line)
{
	char name[NAME_LEN], extra;
	long count;
	int id;

	/*
	 * " %c" matches anything that is left after the arguments: a command
	 * with too many words, or a name of more than NAME_LEN - 1 characters,
	 * is an error, and is not cut short.
	 */
	if (sscanf(line, "GET %d %c", &id, &extra) == 1) {
		if (db_get(&db, id, name) == 0)
			return reply(fd, "OK %s\n", name) < 0;
		return reply(fd, "NOT_FOUND\n") < 0;
	}

	if (sscanf(line, "PUT %d %31s %c", &id, name, &extra) == 2) {
		if (db_put(&db, id, name) == 0)
			return reply(fd, "OK\n") < 0;
		return reply(fd, "ERROR out of memory\n") < 0;
	}

	if (sscanf(line, "DELETE %d %c", &id, &extra) == 1) {
		if (db_delete(&db, id) == 0)
			return reply(fd, "OK\n") < 0;
		return reply(fd, "NOT_FOUND\n") < 0;
	}

	if (strcmp(line, "COMMIT") == 0) {
		count = db_commit(&db, db_path);
		if (count < 0)
			return reply(fd, "ERROR %s\n", strerror(errno)) < 0;
		return reply(fd, "OK %ld records\n", count) < 0;
	}

	if (strcmp(line, "QUIT") == 0) {
		reply(fd, "OK bye\n");
		return 1;
	}

	return reply(fd, "ERROR bad command\n") < 0;
}

/*
 * What each thread runs: read the commands of one client, one line at a
 * time, until the client leaves or sends QUIT.
 *
 * A stream socket keeps no borders between what the client sent with one
 * write and the next: a command can arrive in pieces, and several commands
 * can arrive together.  fgets() collects the bytes up to the newline,
 * however many recv() calls that takes.
 */
static void *connection(void *arg)
{
	char line[LINE_LEN];
	int fd = *(int *)arg;
	size_t len;
	FILE *in;
	int c;

	free(arg);

	/* A stream for reading only; the replies go straight to `fd`. */
	in = fdopen(fd, "r");
	if (in == NULL) {
		perror("fdopen");
		close(fd);
		return NULL;
	}

	while (fgets(line, sizeof(line), in) != NULL) {
		len = strlen(line);

		if (len > 0 && line[len - 1] != '\n' && !feof(in)) {
			/* Too long for the buffer: skip the rest of it. */
			while ((c = fgetc(in)) != EOF && c != '\n')
				;
			if (reply(fd, "ERROR line too long\n") < 0)
				break;
			continue;
		}

		/* Without the newline, and a carriage return if there is one. */
		line[strcspn(line, "\r\n")] = '\0';

		if (run_command(fd, line))
			break;
	}

	/* fclose() closes `fd` too. */
	fclose(in);

	return NULL;
}

int main(int argc, char *argv[])
{
	int listen_fd, fd, port, rc;
	pthread_t thread;
	long loaded;
	int *arg;

	port = argc == 3 ? parse_port(argv[1]) : -1;
	if (port < 0) {
		fprintf(stderr, "Usage: %s <port> <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}
	db_path = argv[2];

	if (db_init(&db) < 0) {
		fprintf(stderr, "cannot create the lock of the database\n");
		exit(EXIT_FAILURE);
	}

	/* Start from what the last COMMIT left, if anything. */
	loaded = db_load(&db, db_path);
	if (loaded < 0)
		exit(EXIT_FAILURE);
	fprintf(stderr, "[server] %ld records loaded from %s\n",
		loaded, db_path);

	listen_fd = listen_tcp(port);
	if (listen_fd < 0)
		exit(EXIT_FAILURE);

	for (;;) {
		fd = accept(listen_fd, NULL, NULL);
		if (fd < 0) {
			perror("accept");
			continue;
		}

		arg = malloc(sizeof(*arg));
		if (arg == NULL) {
			perror("malloc");
			close(fd);
			continue;
		}
		*arg = fd;

		rc = pthread_create(&thread, NULL, connection, arg);
		if (rc != 0) {
			fprintf(stderr, "pthread_create: %s\n", strerror(rc));
			free(arg);
			close(fd);
			continue;
		}
		pthread_detach(thread);
	}

	return 0;
}
