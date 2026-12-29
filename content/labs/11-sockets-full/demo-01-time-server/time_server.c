// SPDX-License-Identifier: BSD-3-Clause

/*
 * A TCP server that tells each client the time, then prints whatever the
 * client sends, until the client closes the connection.  It serves one
 * client at a time.
 *
 *     ./time_server [port]
 *     nc localhost 5000
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_PORT	5000
#define BACKLOG		10
#define BUFFER_SIZE	1024

/* The port in `arg`, from 0 to 65535, or -1 if it is not one. */
static int parse_port(const char *arg)
{
	char *end;
	long port = strtol(arg, &end, 10);

	if (*arg == '\0' || *end != '\0' || port < 0 || port > 65535)
		return -1;

	return port;
}

/* Print the port that `fd` is bound to: with port 0, the kernel picks it. */
static void report_port(int fd)
{
	struct sockaddr_in addr;
	socklen_t len = sizeof(addr);

	if (getsockname(fd, (struct sockaddr *)&addr, &len) == 0)
		fprintf(stderr, "[server] listening on port %d\n",
			ntohs(addr.sin_port));
}

/* Put the current time, as one line of text, in `buf`. */
static size_t format_time(char *buf, size_t size)
{
	time_t now = time(NULL);
	struct tm tm;

	localtime_r(&now, &tm);

	return strftime(buf, size, "%Y-%m-%d %H:%M:%S\n", &tm);
}

int main(int argc, char *argv[])
{
	struct sockaddr_in addr, client;
	socklen_t client_len;
	char buf[BUFFER_SIZE], who[INET_ADDRSTRLEN];
	int listen_fd, fd, port = DEFAULT_PORT, on = 1;
	ssize_t n;
	size_t len;

	if (argc == 2)
		port = parse_port(argv[1]);
	if (argc > 2 || port < 0) {
		fprintf(stderr, "Usage: %s [port]\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	/* A TCP socket: IPv4 (AF_INET), a byte stream. */
	listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (listen_fd < 0) {
		perror("socket");
		exit(EXIT_FAILURE);
	}

	/*
	 * Allow bind() to a port that a recent connection still
	 * holds, so that the server can be restarted at once.
	 */
	if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR,
		       &on, sizeof(on)) < 0) {
		perror("setsockopt");
		exit(EXIT_FAILURE);
	}

	/*
	 * The address: every address of the machine, and the port.
	 * Both go in network byte order, most significant byte first.
	 */
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(port);

	if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		exit(EXIT_FAILURE);
	}

	/* Wait for connections, with up to BACKLOG of them queued. */
	if (listen(listen_fd, BACKLOG) < 0) {
		perror("listen");
		exit(EXIT_FAILURE);
	}

	report_port(listen_fd);

	for (;;) {
		/*
		 * Take the next connection.  accept() returns a new
		 * socket, for this client only, and fills in its address.
		 */
		client_len = sizeof(client);
		fd = accept(listen_fd, (struct sockaddr *)&client, &client_len);
		if (fd < 0) {
			perror("accept");
			continue;
		}

		inet_ntop(AF_INET, &client.sin_addr, who, sizeof(who));
		fprintf(stderr, "[server] connection from %s:%d, socket %d\n",
			who, ntohs(client.sin_port), fd);

		len = format_time(buf, sizeof(buf));
		if (send(fd, buf, len, 0) < 0)
			perror("send");

		/*
		 * Print what the client sends, until recv() returns
		 * 0: the client has closed the connection.
		 */
		while ((n = recv(fd, buf, sizeof(buf), 0)) > 0) {
			fwrite(buf, 1, n, stdout);
			fflush(stdout);
		}
		if (n < 0)
			perror("recv");

		fprintf(stderr, "[server] %s:%d closed the connection\n",
			who, ntohs(client.sin_port));
		close(fd);
	}

	return 0;
}
