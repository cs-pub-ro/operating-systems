// SPDX-License-Identifier: BSD-3-Clause

/*
 * The client of a request and a reply through a Unix socket.
 *
 * It creates a socket of its own, connects it to the path the server is
 * bound to, sends a request and receives the reply on the same socket.
 */

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "utils.h"

#define SOCKET_PATH	"socket_channel"

int main(void)
{
	struct sockaddr_un address;
	char buffer[256] = "gogogo";
	ssize_t n;
	int fd;
	int rc;

	fd = socket(AF_UNIX, SOCK_STREAM, 0);
	DIE(fd < 0, "socket");
	printf("[client] socket(AF_UNIX, SOCK_STREAM) = %d\n", fd);

	memset(&address, 0, sizeof(address));
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, SOCKET_PATH);

	rc = connect(fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "connect");
	printf("[client] connect(%d, \"%s\") done\n", fd, SOCKET_PATH);

	n = send(fd, buffer, strlen(buffer) + 1, 0);
	DIE(n < 0, "send");
	printf("[client] send(%d) = %zd: %s\n", fd, n, buffer);

	n = recv(fd, buffer, sizeof(buffer), 0);
	DIE(n < 0, "recv");
	printf("[client] recv(%d) = %zd: %s\n", fd, n, buffer);

	close(fd);

	return 0;
}
