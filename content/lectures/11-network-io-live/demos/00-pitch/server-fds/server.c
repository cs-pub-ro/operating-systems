// SPDX-License-Identifier: BSD-3-Clause

/*
 * A server that accepts connections and keeps them.
 *
 * It listens on one port, greets every client that connects and then holds
 * the connection open without reading from it.  Each client costs the server
 * one more file descriptor, which is what the demo is about: look at the
 * table of the server with lsof or in /proc while clients come.
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "utils.h"

#define PORT		4242
#define BACKLOG		16

int main(void)
{
	struct sockaddr_in address;
	struct sockaddr_in peer;
	socklen_t peer_length;
	char greeting[96];
	int clients = 0;
	int listen_fd;
	int fd;
	int on = 1;
	int rc;

	setvbuf(stdout, NULL, _IOLBF, 0);

	listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	DIE(listen_fd < 0, "socket");

	/* Let the port be used again at once after the server is stopped. */
	rc = setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
	DIE(rc < 0, "setsockopt");

	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons(PORT);
	address.sin_addr.s_addr = htonl(INADDR_ANY);

	rc = bind(listen_fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "bind");

	rc = listen(listen_fd, BACKLOG);
	DIE(rc < 0, "listen");

	printf("[server] PID %d, listening on port %d with descriptor %d\n",
	       getpid(), PORT, listen_fd);

	while (1) {
		peer_length = sizeof(peer);
		fd = accept(listen_fd, (struct sockaddr *)&peer, &peer_length);
		DIE(fd < 0, "accept");

		clients++;
		printf("[server] accept(%d) = %d: client %d, from %s:%d\n",
		       listen_fd, fd, clients, inet_ntoa(peer.sin_addr),
		       ntohs(peer.sin_port));

		snprintf(greeting, sizeof(greeting),
			 "hello, client %d; the server holds you as descriptor %d\n",
			 clients, fd);
		rc = send(fd, greeting, strlen(greeting), 0);
		DIE(rc < 0, "send");

		/* The connection is kept: fd is never closed. */
	}

	return 0;
}
