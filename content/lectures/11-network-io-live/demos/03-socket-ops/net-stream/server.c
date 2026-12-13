// SPDX-License-Identifier: BSD-3-Clause

/*
 * The server of a request and a reply through a stream network socket (TCP).
 *
 * The calls are those of the Unix socket server; the address is a port
 * instead of a path.  For each client, accept() returns a connection socket
 * and says where the client is: its IP address and its port.  Stop the
 * server with Ctrl+C.
 */

#include <arpa/inet.h>
#include <ctype.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "utils.h"

#define PORT		4242
#define BACKLOG		10

int main(void)
{
	struct sockaddr_in address;
	struct sockaddr_in peer;
	socklen_t peer_length;
	char buffer[256];
	int listen_fd;
	int on = 1;
	ssize_t n;
	ssize_t i;
	int fd;
	int rc;

	setvbuf(stdout, NULL, _IOLBF, 0);

	listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	DIE(listen_fd < 0, "socket");
	printf("[server] socket(AF_INET, SOCK_STREAM) = %d\n", listen_fd);

	/* Let the port be used again at once after the server is stopped. */
	rc = setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
	DIE(rc < 0, "setsockopt");

	/* Any address of this machine, port 4242. */
	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons(PORT);
	address.sin_addr.s_addr = htonl(INADDR_ANY);

	rc = bind(listen_fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "bind");
	printf("[server] bind(%d, 0.0.0.0:%d) done\n", listen_fd, PORT);

	rc = listen(listen_fd, BACKLOG);
	DIE(rc < 0, "listen");
	printf("[server] listen(%d) done\n", listen_fd);

	while (1) {
		printf("[server] accept(%d) ...\n", listen_fd);
		peer_length = sizeof(peer);
		fd = accept(listen_fd, (struct sockaddr *)&peer, &peer_length);
		DIE(fd < 0, "accept");
		printf("[server] accept(%d) = %d: a client at %s:%d\n",
		       listen_fd, fd, inet_ntoa(peer.sin_addr),
		       ntohs(peer.sin_port));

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
