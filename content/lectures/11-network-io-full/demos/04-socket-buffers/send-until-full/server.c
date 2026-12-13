// SPDX-License-Identifier: BSD-3-Clause

/*
 * A server that accepts a connection and does not read from it.
 *
 * What the client sends piles up in the buffers of the two sockets.  When
 * ENTER is pressed, the server starts receiving and goes on until the client
 * closes the connection.
 */

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "utils.h"

#define SOCKET_PATH	"full.socket"

static char buffer[65536];

int main(void)
{
	struct sockaddr_un address;
	long total = 0;
	int calls = 0;
	int listen_fd;
	ssize_t n;
	int fd;
	int rc;

	setvbuf(stdout, NULL, _IOLBF, 0);

	listen_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	DIE(listen_fd < 0, "socket");

	unlink(SOCKET_PATH);

	memset(&address, 0, sizeof(address));
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, SOCKET_PATH);

	rc = bind(listen_fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "bind");

	rc = listen(listen_fd, 1);
	DIE(rc < 0, "listen");
	printf("[server] waiting for a client on \"%s\"\n", SOCKET_PATH);

	fd = accept(listen_fd, NULL, NULL);
	DIE(fd < 0, "accept");
	printf("[server] accept(%d) = %d; not receiving anything yet\n",
	       listen_fd, fd);
	printf("[server] press ENTER to start receiving ...\n");
	getchar();

	while (1) {
		n = recv(fd, buffer, sizeof(buffer), 0);
		DIE(n < 0, "recv");
		if (n == 0)
			break;
		total += n;
		calls++;
	}
	printf("[server] recv(%d) = 0: the client closed the connection\n", fd);
	printf("[server] %ld bytes received, in %d calls\n", total, calls);

	close(fd);
	close(listen_fd);
	unlink(SOCKET_PATH);

	return 0;
}
