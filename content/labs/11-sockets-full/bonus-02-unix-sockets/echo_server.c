// SPDX-License-Identifier: BSD-3-Clause

/*
 * The echo server, on a TCP port or on a UNIX socket: only the address
 * changes.  It serves one client at a time, and does not print what it
 * echoes, so that the time it takes is the time of the socket.
 *
 *     ./echo_server tcp <port>
 *     ./echo_server unix <path>
 *
 * Ctrl+C (SIGINT) or SIGTERM ends it, and the UNIX socket is removed.
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#define BACKLOG		10
#define BUFFER_SIZE	4096

/* Set by the handler of SIGINT and SIGTERM: time to stop. */
static volatile sig_atomic_t stop_requested;

static void on_stop(int signo)
{
	(void)signo;
	stop_requested = 1;
}

/*
 * Without SA_RESTART, the signal makes accept() or recv() fail with EINTR,
 * and the program gets to see that it has to stop.
 */
static void install_handlers(void)
{
	struct sigaction sa;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = on_stop;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;

	if (sigaction(SIGINT, &sa, NULL) < 0 ||
	    sigaction(SIGTERM, &sa, NULL) < 0) {
		perror("sigaction");
		exit(EXIT_FAILURE);
	}
}

/* The port in `arg`, from 0 to 65535, or -1 if it is not one. */
static int parse_port(const char *arg)
{
	char *end;
	long port = strtol(arg, &end, 10);

	if (*arg == '\0' || *end != '\0' || port < 0 || port > 65535)
		return -1;

	return port;
}

/* A TCP socket that listens on `port`, on the loopback address. */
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

/*
 * A UNIX socket that listens at `path`.  The address is a file name, and
 * bind() creates the file: a socket file, `s` in `ls -l`.
 */
static int listen_unix(const char *path)
{
	struct sockaddr_un addr;
	int fd;

	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	if (strlen(path) >= sizeof(addr.sun_path)) {
		fprintf(stderr, "%s: the path is too long for a socket\n", path);
		return -1;
	}
	strcpy(addr.sun_path, path);

	fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (fd < 0) {
		perror("socket");
		return -1;
	}

	/*
	 * A socket file left by an earlier run makes bind() fail with
	 * EADDRINUSE, even with nobody listening: remove it first.
	 */
	if (unlink(path) < 0 && errno != ENOENT) {
		perror(path);
		goto fail;
	}

	if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		goto fail;
	}
	if (listen(fd, BACKLOG) < 0) {
		perror("listen");
		goto fail;
	}

	fprintf(stderr, "[server] listening on %s\n", path);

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
			if (errno == EINTR && !stop_requested)
				continue;
			return -1;
		}
		done += n;
	}

	return 0;
}

/* Echo what the client sends, until it leaves or the server is stopped. */
static void serve(int fd)
{
	char buf[BUFFER_SIZE];
	ssize_t n;

	while (!stop_requested) {
		n = recv(fd, buf, sizeof(buf), 0);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			perror("recv");
			break;
		}
		if (n == 0)
			break;
		if (send_all(fd, buf, n) < 0)
			break;
	}
}

int main(int argc, char *argv[])
{
	const char *path = NULL;
	int listen_fd, fd, port = -1;

	if (argc == 3 && strcmp(argv[1], "tcp") == 0)
		port = parse_port(argv[2]);
	else if (argc == 3 && strcmp(argv[1], "unix") == 0)
		path = argv[2];
	if (port < 0 && path == NULL) {
		fprintf(stderr, "Usage: %s tcp <port> | unix <path>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	listen_fd = path != NULL ? listen_unix(path) : listen_tcp(port);
	if (listen_fd < 0)
		exit(EXIT_FAILURE);

	install_handlers();

	while (!stop_requested) {
		fd = accept(listen_fd, NULL, NULL);
		if (fd < 0) {
			if (errno != EINTR)
				perror("accept");
			continue;
		}
		serve(fd);
		close(fd);
	}

	/*
	 * The socket file outlives the process, as any file does: remove it,
	 * so that the next run, or a client, does not find a stale one.
	 */
	close(listen_fd);
	if (path != NULL && unlink(path) < 0)
		perror(path);

	fprintf(stderr, "[server] stopped\n");

	return 0;
}
