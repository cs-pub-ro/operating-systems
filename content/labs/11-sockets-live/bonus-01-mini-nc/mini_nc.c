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
	struct addrinfo hints, *list;
	int rc;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_UNSPEC;		/* IPv4 or IPv6 */
	hints.ai_socktype = SOCK_STREAM;	/* TCP */

	rc = getaddrinfo(host, port, &hints, &list);
	if (rc != 0) {
		/* getaddrinfo() does not set errno: it returns its own code. */
		fprintf(stderr, "%s: %s\n", host, gai_strerror(rc));
		return -1;
	}

	/*
	 * TODO 1: `list` is a linked list of addresses, through ai_next.
	 * Try each in turn, until one works:
	 *   - socket(), with the ai_family, ai_socktype and ai_protocol of
	 *     the address;
	 *   - connect(), to ai_addr, of length ai_addrlen;
	 *   - if either fails, keep errno, close the socket if there is
	 *     one, and go on with the next address.
	 * Then free the list with freeaddrinfo().  If no address worked,
	 * print "<host> port <port>: <error>", with strerror() of the last
	 * errno, and return -1.  Otherwise return the socket.
	 */
	freeaddrinfo(list);
	fprintf(stderr, "%s port %s: not connecting yet\n", host, port);

	return -1;
}

int main(int argc, char *argv[])
{
	char buf[BUFFER_SIZE];
	int sock;
	ssize_t n;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <host> <port>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	sock = connect_to(argv[1], argv[2]);
	if (sock < 0)
		exit(EXIT_FAILURE);

	/*
	 * TODO 2: this version sends all of its input, then prints what the
	 * server sends.  Nothing that the server sends is printed before the
	 * input ends, and a server that echoes a large input waits for the
	 * client to read, while the client waits for it to read.
	 *
	 * Replace the two loops with one, around poll(), on an array of two
	 * struct pollfd: the standard input and the socket, both with POLLIN.
	 * poll() returns when either has something; `revents` says which.
	 *   - The standard input (POLLIN, POLLHUP or POLLERR in revents):
	 *     read(), and send what it returns to the server with write_all().
	 *   - The socket: recv(), and write what it returns to the standard
	 *     output.  0 means that the server has closed the connection:
	 *     the loop ends.
	 *   - poll() and the calls after it can fail with EINTR: go on.
	 *
	 * TODO 3: when read() returns 0, the input has ended.  Tell the
	 * server, with shutdown(sock, SHUT_WR): its recv() returns 0, and the
	 * other direction stays open.  Then set the descriptor of the
	 * standard input in the array to -1: poll() leaves it out.
	 */
	while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
		if (write_all(sock, buf, n, 1) < 0) {
			perror("send");
			exit(EXIT_FAILURE);
		}
	}

	while ((n = recv(sock, buf, sizeof(buf), 0)) > 0) {
		if (write_all(STDOUT_FILENO, buf, n, 0) < 0) {
			perror("write");
			exit(EXIT_FAILURE);
		}
	}

	close(sock);

	return 0;
}
