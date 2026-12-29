// SPDX-License-Identifier: BSD-3-Clause

/*
 * A TCP client, like `nc -N <host> <port>`: what it reads from its standard
 * input goes to the server, and what the server sends goes to its standard
 * output.  At the end of its input, it tells the server that it will send
 * nothing more, and goes on printing until the server closes the
 * connection.
 *
 *     ./mini_nc <host> <port>
 *     ./mini_nc localhost 5000
 */

#include <errno.h>
#include <netdb.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define BUFFER_SIZE	4096

/*
 * Write all `len` bytes at `buf` to `fd`, with send() on a socket and
 * write() on anything else.  Returns 0, or -1.
 */
static int write_all(int fd, const char *buf, size_t len, int is_socket)
{
	size_t done = 0;
	ssize_t n;

	while (done < len) {
		if (is_socket)
			n = send(fd, buf + done, len - done, MSG_NOSIGNAL);
		else
			n = write(fd, buf + done, len - done);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		done += n;
	}

	return 0;
}

/*
 * Connect to `host` and `port`.  A name can have several addresses, an
 * IPv6 and an IPv4 one for example, and each is tried in turn, in the order
 * that getaddrinfo() gives them.  Returns the socket, or -1.
 */
static int connect_to(const char *host, const char *port)
{
	struct addrinfo hints, *list, *ai;
	int fd = -1, rc, error = 0;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_UNSPEC;		/* IPv4 or IPv6 */
	hints.ai_socktype = SOCK_STREAM;	/* TCP */

	rc = getaddrinfo(host, port, &hints, &list);
	if (rc != 0) {
		/* getaddrinfo() does not set errno: it returns its own code. */
		fprintf(stderr, "%s: %s\n", host, gai_strerror(rc));
		return -1;
	}

	for (ai = list; ai != NULL; ai = ai->ai_next) {
		fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
		if (fd < 0) {
			error = errno;
			continue;
		}
		if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0)
			break;
		error = errno;
		close(fd);
		fd = -1;
	}

	freeaddrinfo(list);

	if (fd < 0)
		fprintf(stderr, "%s port %s: %s\n", host, port, strerror(error));

	return fd;
}

int main(int argc, char *argv[])
{
	char buf[BUFFER_SIZE];
	struct pollfd fds[2];
	int sock;
	ssize_t n;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <host> <port>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	sock = connect_to(argv[1], argv[2]);
	if (sock < 0)
		exit(EXIT_FAILURE);

	fds[0].fd = STDIN_FILENO;
	fds[0].events = POLLIN;
	fds[1].fd = sock;
	fds[1].events = POLLIN;

	/*
	 * Wait for whichever side has something.  A read() from the
	 * standard input could wait for ever while the server has data
	 * to show, and a recv() could wait while the user types.
	 */
	for (;;) {
		if (poll(fds, 2, -1) < 0) {
			if (errno == EINTR)
				continue;
			perror("poll");
			exit(EXIT_FAILURE);
		}

		/*
		 * POLLHUP comes with the end of a pipe: there may be data
		 * left to read first, and read() then returns 0.
		 */
		if (fds[0].revents & (POLLIN | POLLHUP | POLLERR)) {
			n = read(STDIN_FILENO, buf, sizeof(buf));
			if (n < 0 && errno != EINTR) {
				perror("read");
				exit(EXIT_FAILURE);
			}
			if (n == 0) {
				/*
				 * The end of the input: send nothing more, and
				 * let the server know, with a 0 at its recv().
				 * The other direction stays open.
				 */
				shutdown(sock, SHUT_WR);
				/* A negative descriptor is left out by poll(). */
				fds[0].fd = -1;
			}
			if (n > 0 && write_all(sock, buf, n, 1) < 0) {
				perror("send");
				exit(EXIT_FAILURE);
			}
		}

		if (fds[1].revents & (POLLIN | POLLHUP | POLLERR)) {
			n = recv(sock, buf, sizeof(buf), 0);
			if (n < 0 && errno != EINTR) {
				perror("recv");
				exit(EXIT_FAILURE);
			}
			/* 0: the server has closed the connection. */
			if (n == 0)
				break;
			if (n > 0 && write_all(STDOUT_FILENO, buf, n, 0) < 0) {
				perror("write");
				exit(EXIT_FAILURE);
			}
		}
	}

	close(sock);

	return 0;
}
