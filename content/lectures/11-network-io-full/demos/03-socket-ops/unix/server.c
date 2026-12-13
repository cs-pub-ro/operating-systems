// SPDX-License-Identifier: BSD-3-Clause

/*
 * The server of a request and a reply through a Unix socket.
 *
 * It creates a socket, gives it a path in the file system and waits for
 * clients.  Each client gets a connection socket of its own: the server
 * receives a request on it and sends the reply back on the same socket, in
 * capitals.  Stop the server with Ctrl+C.
 */

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "utils.h"

#define SOCKET_PATH	"socket_channel"
#define BACKLOG		10

int main(void)
{
	struct sockaddr_un address;
	char buffer[256];
	int listen_fd;
	int fd;
	ssize_t n;
	ssize_t i;
	int rc;

	setvbuf(stdout, NULL, _IOLBF, 0);

	listen_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	DIE(listen_fd < 0, "socket");
	printf("[server] socket(AF_UNIX, SOCK_STREAM) = %d\n", listen_fd);

	/* The path may be left from an earlier run; bind() needs it free. */
	unlink(SOCKET_PATH);

	memset(&address, 0, sizeof(address));
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, SOCKET_PATH);

	rc = bind(listen_fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "bind");
	printf("[server] bind(%d, \"%s\") done\n", listen_fd, SOCKET_PATH);

	rc = listen(listen_fd, BACKLOG);
	DIE(rc < 0, "listen");
	printf("[server] listen(%d) done\n", listen_fd);

	while (1) {
		/* Wait for a client, and get a new socket for talking to it. */
		printf("[server] accept(%d) ...\n", listen_fd);
		fd = accept(listen_fd, NULL, NULL);
		DIE(fd < 0, "accept");
		printf("[server] accept(%d) = %d\n", listen_fd, fd);

		n = recv(fd, buffer, sizeof(buffer), 0);
		DIE(n < 0, "recv");
		printf("[server] recv(%d) = %zd: %s\n", fd, n, buffer);

		for (i = 0; i < n; i++)
			buffer[i] = toupper(buffer[i]);

		n = send(fd, buffer, n, 0);
		DIE(n < 0, "send");
		printf("[server] send(%d) = %zd: %s\n", fd, n, buffer);

		close(fd);
	}

	return 0;
}
