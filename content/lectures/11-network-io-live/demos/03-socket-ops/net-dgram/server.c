// SPDX-License-Identifier: BSD-3-Clause

/*
 * The server of a request and a reply through a datagram network socket
 * (UDP).
 *
 * There is no listen() and no accept(): the server has one socket, bound to
 * a port, and every message from every client arrives on it.  recvfrom()
 * says who sent each message, and sendto() needs that address to send the
 * reply.  Stop the server with Ctrl+C.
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

int main(void)
{
	struct sockaddr_in address;
	struct sockaddr_in peer;
	socklen_t peer_length;
	char buffer[256];
	ssize_t n;
	ssize_t i;
	int fd;
	int rc;

	setvbuf(stdout, NULL, _IOLBF, 0);

	fd = socket(AF_INET, SOCK_DGRAM, 0);
	DIE(fd < 0, "socket");
	printf("[server] socket(AF_INET, SOCK_DGRAM) = %d\n", fd);

	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons(PORT);
	address.sin_addr.s_addr = htonl(INADDR_ANY);

	rc = bind(fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "bind");
	printf("[server] bind(%d, 0.0.0.0:%d) done\n", fd, PORT);

	while (1) {
		printf("[server] recvfrom(%d) ...\n", fd);
		peer_length = sizeof(peer);
		n = recvfrom(fd, buffer, sizeof(buffer), 0,
			     (struct sockaddr *)&peer, &peer_length);
		DIE(n < 0, "recvfrom");
		printf("[server] recvfrom(%d) = %zd: %s, from %s:%d\n", fd, n,
		       buffer, inet_ntoa(peer.sin_addr), ntohs(peer.sin_port));

		for (i = 0; i < n; i++)
			buffer[i] = toupper(buffer[i]);

		n = sendto(fd, buffer, n, 0, (struct sockaddr *)&peer,
			   peer_length);
		DIE(n < 0, "sendto");
		printf("[server] sendto(%d) = %zd: %s, to %s:%d\n", fd, n,
		       buffer, inet_ntoa(peer.sin_addr), ntohs(peer.sin_port));
	}

	return 0;
}
