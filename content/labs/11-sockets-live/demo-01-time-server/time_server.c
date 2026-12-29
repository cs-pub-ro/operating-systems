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
	char buf[BUFFER_SIZE], who[INET_ADDRSTRLEN];
	int listen_fd = -1, fd = -1, port = DEFAULT_PORT;
	size_t len;

	if (argc == 2)
		port = parse_port(argv[1]);
	if (argc > 2 || port < 0) {
		fprintf(stderr, "Usage: %s [port]\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	/*
	 * TODO 1: create a TCP socket, IPv4 (AF_INET) and a byte stream
	 * (SOCK_STREAM), and keep it in `listen_fd`.  Check the result.
	 */

	/*
	 * TODO 2: set the option SO_REUSEADDR on the socket, with
	 * setsockopt() and an int set to 1.  It allows bind() to a port that
	 * a recent connection still holds, so that the server can be
	 * restarted at once.
	 */

	/*
	 * TODO 3: fill in `addr`: the family, AF_INET; the address,
	 * INADDR_ANY (every address of the machine); and the port.  The
	 * address goes through htonl() and the port through htons(): both
	 * are stored in network byte order, most significant byte first.
	 * Then bind() the socket to `addr`.
	 */
	memset(&addr, 0, sizeof(addr));

	/* TODO 4: listen(), with up to BACKLOG connections waiting. */

	if (listen_fd < 0) {
		fprintf(stderr, "no socket yet: start with TODO 1\n");
		exit(EXIT_FAILURE);
	}

	report_port(listen_fd);

	for (;;) {
		/*
		 * TODO 5: replace the two lines below with accept().  It takes
		 * the next connection from the queue of listen() and returns a
		 * new socket, for this client only: keep it in `fd`.  Give it
		 * `client` and a socklen_t set to sizeof(client), and it fills
		 * in the address of the client.  On an error, print it and go
		 * on with the next connection.
		 */
		fprintf(stderr, "[server] not accepting connections yet\n");
		pause();

		inet_ntop(AF_INET, &client.sin_addr, who, sizeof(who));
		fprintf(stderr, "[server] connection from %s:%d, socket %d\n",
			who, ntohs(client.sin_port), fd);

		len = format_time(buf, sizeof(buf));
		if (send(fd, buf, len, 0) < 0)
			perror("send");

		/*
		 * TODO 6: print what the client sends, until recv() returns 0:
		 * the client has closed the connection.  Write the bytes to the
		 * standard output with fwrite(), and fflush() it after each
		 * block.
		 */

		fprintf(stderr, "[server] %s:%d closed the connection\n",
			who, ntohs(client.sin_port));
		close(fd);
	}

	return 0;
}
