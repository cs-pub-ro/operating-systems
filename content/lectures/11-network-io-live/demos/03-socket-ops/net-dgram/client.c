// SPDX-License-Identifier: BSD-3-Clause

/*
 * The client of a request and a reply through a datagram network socket
 * (UDP).
 *
 * There is no connect(): the client creates a socket and sends a message to
 * an address.  Nothing tells it whether a server is there; if none is, the
 * client waits for a reply that does not come, and gives up after two
 * seconds.
 *
 *     ./client [server-ip-address]
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "utils.h"

#define PORT		4242

int main(int argc, char *argv[])
{
	const char *server_ip = argc > 1 ? argv[1] : "127.0.0.1";
	struct timeval timeout = { .tv_sec = 2 };
	struct sockaddr_in address;
	char buffer[256] = "gogogo";
	ssize_t n;
	int fd;
	int rc;

	fd = socket(AF_INET, SOCK_DGRAM, 0);
	DIE(fd < 0, "socket");
	printf("[client] socket(AF_INET, SOCK_DGRAM) = %d\n", fd);

	/* Do not wait for a reply for ever. */
	rc = setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
	DIE(rc < 0, "setsockopt");

	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons(PORT);
	rc = inet_pton(AF_INET, server_ip, &address.sin_addr);
	if (rc != 1) {
		fprintf(stderr, "%s is not an IPv4 address\n", server_ip);
		return 1;
	}

	n = sendto(fd, buffer, strlen(buffer) + 1, 0,
		   (struct sockaddr *)&address, sizeof(address));
	DIE(n < 0, "sendto");
	printf("[client] sendto(%d, %s:%d) = %zd: %s\n", fd, server_ip, PORT,
	       n, buffer);

	n = recvfrom(fd, buffer, sizeof(buffer), 0, NULL, NULL);
	if (n < 0) {
		printf("[client] recvfrom(%d) = -1: %s\n", fd, strerror(errno));
		return 1;
	}
	printf("[client] recvfrom(%d) = %zd: %s\n", fd, n, buffer);

	close(fd);

	return 0;
}
