// SPDX-License-Identifier: BSD-3-Clause

/*
 * A socket is a file descriptor.
 *
 * The program creates sockets of several kinds and prints the descriptor
 * each call returns and the sizes of the two buffers of each socket.  Then
 * it lists its own descriptor table, and sends a message each way through
 * one connected pair, which a pipe cannot do.
 */

#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "utils.h"

static void print_buffers(int fd)
{
	socklen_t length;
	int send_size;
	int recv_size;
	int rc;

	length = sizeof(send_size);
	rc = getsockopt(fd, SOL_SOCKET, SO_SNDBUF, &send_size, &length);
	DIE(rc < 0, "getsockopt");

	length = sizeof(recv_size);
	rc = getsockopt(fd, SOL_SOCKET, SO_RCVBUF, &recv_size, &length);
	DIE(rc < 0, "getsockopt");

	printf("   descriptor %d: send buffer %d bytes, receive buffer %d bytes\n",
	       fd, send_size, recv_size);
}

static void print_table(void)
{
	char path[64];
	char target[256];
	ssize_t n;
	int fd;

	for (fd = 0; fd < 16; fd++) {
		snprintf(path, sizeof(path), "/proc/self/fd/%d", fd);
		n = readlink(path, target, sizeof(target) - 1);
		if (n < 0)
			continue;
		target[n] = '\0';
		printf("   %d -> %s\n", fd, target);
	}
}

int main(void)
{
	char buffer[16];
	int pair[2];
	ssize_t n;
	int unix_fd;
	int tcp_fd;
	int udp_fd;
	int rc;

	printf("1. every call that creates a socket returns a descriptor\n");

	unix_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	DIE(unix_fd < 0, "socket");
	printf("   socket(AF_UNIX, SOCK_STREAM) = %d\n", unix_fd);

	tcp_fd = socket(AF_INET, SOCK_STREAM, 0);
	DIE(tcp_fd < 0, "socket");
	printf("   socket(AF_INET, SOCK_STREAM) = %d\n", tcp_fd);

	udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
	DIE(udp_fd < 0, "socket");
	printf("   socket(AF_INET, SOCK_DGRAM)  = %d\n", udp_fd);

	/* Two sockets, already connected to each other. */
	rc = socketpair(AF_UNIX, SOCK_STREAM, 0, pair);
	DIE(rc < 0, "socketpair");
	printf("   socketpair(AF_UNIX, SOCK_STREAM) = %d and %d\n", pair[0],
	       pair[1]);

	printf("\n2. every socket has two buffers\n");
	print_buffers(unix_fd);
	print_buffers(tcp_fd);
	print_buffers(udp_fd);
	print_buffers(pair[0]);
	print_buffers(pair[1]);

	printf("\n3. the descriptor table of this process\n");
	print_table();

	printf("\n4. one pair of sockets carries data both ways\n");

	n = send(pair[0], "ping", 5, 0);
	DIE(n < 0, "send");
	n = recv(pair[1], buffer, sizeof(buffer), 0);
	DIE(n < 0, "recv");
	printf("   send(%d) then recv(%d) = %zd: %s\n", pair[0], pair[1], n,
	       buffer);

	n = send(pair[1], "pong", 5, 0);
	DIE(n < 0, "send");
	n = recv(pair[0], buffer, sizeof(buffer), 0);
	DIE(n < 0, "recv");
	printf("   send(%d) then recv(%d) = %zd: %s\n", pair[1], pair[0], n,
	       buffer);

	return 0;
}
