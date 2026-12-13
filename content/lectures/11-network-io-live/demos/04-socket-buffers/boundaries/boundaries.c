// SPDX-License-Identifier: BSD-3-Clause

/*
 * What recv() returns, on a stream socket and on a datagram socket.
 *
 * Three messages are sent through a connected pair of sockets, with three
 * calls, and then received.  On a stream socket the three arrive as one run
 * of bytes, and each recv() takes as much of it as it asked for.  On a
 * datagram socket each recv() returns one message, as it was sent.
 */

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "utils.h"

static const char * const messages[] = { "one", "two", "three" };

static void send_three(int fd)
{
	ssize_t n;
	int i;

	for (i = 0; i < 3; i++) {
		n = send(fd, messages[i], strlen(messages[i]), 0);
		DIE(n < 0, "send");
		printf("   send(\"%s\") = %zd\n", messages[i], n);
	}
}

static void receive(int fd, size_t count)
{
	char buffer[64];
	ssize_t n;

	n = recv(fd, buffer, count, 0);
	DIE(n < 0, "recv");
	buffer[n] = '\0';
	printf("   recv(up to %zu bytes) = %zd: \"%s\"\n", count, n, buffer);
}

int main(void)
{
	int pair[2];
	int rc;

	printf("1. a stream socket (SOCK_STREAM)\n");
	rc = socketpair(AF_UNIX, SOCK_STREAM, 0, pair);
	DIE(rc < 0, "socketpair");

	send_three(pair[0]);
	receive(pair[1], 4);
	receive(pair[1], 32);

	close(pair[0]);
	receive(pair[1], 32);
	close(pair[1]);

	printf("\n2. a datagram socket (SOCK_DGRAM)\n");
	rc = socketpair(AF_UNIX, SOCK_DGRAM, 0, pair);
	DIE(rc < 0, "socketpair");

	send_three(pair[0]);
	receive(pair[1], 32);
	receive(pair[1], 32);
	receive(pair[1], 4);

	close(pair[0]);
	close(pair[1]);

	return 0;
}
