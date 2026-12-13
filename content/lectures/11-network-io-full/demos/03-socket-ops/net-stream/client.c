// SPDX-License-Identifier: BSD-3-Clause

/*
 * The client of a request and a reply through a stream network socket (TCP).
 *
 * It connects to a server by IP address and port, 127.0.0.1 unless another
 * address is given, and prints the address the kernel chose for its own end
 * of the connection.
 *
 *     ./client [server-ip-address]
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "utils.h"

#define PORT		4242

int main(int argc, char *argv[])
{
	const char *server_ip = argc > 1 ? argv[1] : "127.0.0.1";
	struct sockaddr_in address;
	struct sockaddr_in local;
	socklen_t local_length;
	char buffer[256] = "gogogo";
	ssize_t n;
	int fd;
	int rc;

	fd = socket(AF_INET, SOCK_STREAM, 0);
	DIE(fd < 0, "socket");
	printf("[client] socket(AF_INET, SOCK_STREAM) = %d\n", fd);

	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons(PORT);
	rc = inet_pton(AF_INET, server_ip, &address.sin_addr);
	if (rc != 1) {
		fprintf(stderr, "%s is not an IPv4 address\n", server_ip);
		return 1;
	}

	rc = connect(fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "connect");

	/* The client did not call bind(): the kernel picked a free port. */
	local_length = sizeof(local);
	rc = getsockname(fd, (struct sockaddr *)&local, &local_length);
	DIE(rc < 0, "getsockname");
	printf("[client] connect(%d, %s:%d) done, from %s:%d\n", fd, server_ip,
	       PORT, inet_ntoa(local.sin_addr), ntohs(local.sin_port));

	n = send(fd, buffer, strlen(buffer) + 1, 0);
	DIE(n < 0, "send");
	printf("[client] send(%d) = %zd: %s\n", fd, n, buffer);

	n = recv(fd, buffer, sizeof(buffer), 0);
	DIE(n < 0, "recv");
	printf("[client] recv(%d) = %zd: %s\n", fd, n, buffer);

	close(fd);

	return 0;
}
