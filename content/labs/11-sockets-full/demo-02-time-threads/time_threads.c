// SPDX-License-Identifier: BSD-3-Clause

/*
 * A TCP server that sends the time to each of its clients once a second,
 * until the client leaves.  Each connection has a thread of its own.
 *
 *     ./time_threads [port]
 *     nc localhost 5000
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_PORT	5000
#define BACKLOG		10
#define LINE_LEN	64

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
 * A socket that listens on `port`, on every address of the machine: the
 * calls of the first demo.  Returns the socket, or -1.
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
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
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

/* Put the current time, as one line of text, in `buf`. */
static size_t format_time(char *buf, size_t size)
{
	time_t now = time(NULL);
	struct tm tm;

	localtime_r(&now, &tm);

	return strftime(buf, size, "%Y-%m-%d %H:%M:%S\n", &tm);
}

/*
 * What each thread runs: send the time once a second, until a send()
 * fails because the client has gone.
 */
static void *serve(void *arg)
{
	char line[LINE_LEN];
	int fd = *(int *)arg;
	size_t len;

	/* The socket number is copied: the memory belongs to this thread. */
	free(arg);

	fprintf(stderr, "[thread] serving socket %d\n", fd);

	for (;;) {
		len = format_time(line, sizeof(line));

		/*
		 * MSG_NOSIGNAL: a send() to a client that has closed fails
		 * with EPIPE, and does not raise SIGPIPE, which would end the
		 * whole process, with every other client in it.
		 */
		if (send(fd, line, len, MSG_NOSIGNAL) < 0) {
			fprintf(stderr, "[thread] socket %d: %s\n",
				fd, strerror(errno));
			break;
		}

		sleep(1);
	}

	close(fd);

	return NULL;
}

int main(int argc, char *argv[])
{
	int listen_fd, fd, port = DEFAULT_PORT, rc;
	pthread_t thread;
	int *arg;

	if (argc == 2)
		port = parse_port(argv[1]);
	if (argc > 2 || port < 0) {
		fprintf(stderr, "Usage: %s [port]\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	listen_fd = listen_tcp(port);
	if (listen_fd < 0)
		exit(EXIT_FAILURE);

	for (;;) {
		fd = accept(listen_fd, NULL, NULL);
		if (fd < 0) {
			perror("accept");
			continue;
		}

		/*
		 * Each thread gets the socket number in memory of its own.
		 * The address of `fd` would be shared by all of them, and the
		 * next accept() overwrites it, maybe before the thread has
		 * read it.
		 */
		arg = malloc(sizeof(*arg));
		if (arg == NULL) {
			perror("malloc");
			close(fd);
			continue;
		}
		*arg = fd;

		rc = pthread_create(&thread, NULL, serve, arg);
		if (rc != 0) {
			fprintf(stderr, "pthread_create: %s\n", strerror(rc));
			free(arg);
			close(fd);
			continue;
		}

		/*
		 * Nobody waits for the thread: detached, its resources are
		 * released as soon as it returns.
		 */
		pthread_detach(thread);
	}

	return 0;
}
