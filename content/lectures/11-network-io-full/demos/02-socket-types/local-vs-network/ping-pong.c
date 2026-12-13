// SPDX-License-Identifier: BSD-3-Clause

/*
 * The same exchange over a Unix socket and over a network socket.
 *
 * A parent and its child send one byte back and forth, many times, and the
 * program reports how long a round trip takes.  The two processes are on
 * the same machine in both cases; what changes is the kind of socket, and
 * so the path the byte takes through the kernel.
 *
 *     ./ping-pong unix          a Unix socket, named by a path
 *     ./ping-pong tcp           a network socket, to 127.0.0.1
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "utils.h"

#define ROUNDS		200000
#define PORT		4242
#define SOCKET_PATH	"ping-pong.socket"

static double seconds(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* Fill in the address of the server, for the kind of socket asked for. */
static socklen_t make_address(int use_tcp, struct sockaddr_storage *storage)
{
	struct sockaddr_in *inet = (struct sockaddr_in *)storage;
	struct sockaddr_un *local = (struct sockaddr_un *)storage;

	memset(storage, 0, sizeof(*storage));

	if (use_tcp) {
		inet->sin_family = AF_INET;
		inet->sin_port = htons(PORT);
		inet->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		return sizeof(*inet);
	}

	local->sun_family = AF_UNIX;
	strcpy(local->sun_path, SOCKET_PATH);
	return sizeof(*local);
}

/* Send each byte at once, without waiting to group it with others. */
static void no_delay(int fd)
{
	int on = 1;
	int rc;

	rc = setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
	DIE(rc < 0, "setsockopt");
}

static void client(int use_tcp)
{
	struct sockaddr_storage address;
	socklen_t length;
	char byte = 'x';
	ssize_t n;
	int fd;
	int rc;
	int i;

	length = make_address(use_tcp, &address);

	fd = socket(use_tcp ? AF_INET : AF_UNIX, SOCK_STREAM, 0);
	DIE(fd < 0, "socket");
	if (use_tcp)
		no_delay(fd);

	rc = connect(fd, (struct sockaddr *)&address, length);
	DIE(rc < 0, "connect");

	for (i = 0; i < ROUNDS; i++) {
		n = send(fd, &byte, 1, 0);
		DIE(n < 0, "send");
		n = recv(fd, &byte, 1, 0);
		DIE(n < 0, "recv");
	}

	close(fd);
}

int main(int argc, char *argv[])
{
	struct sockaddr_storage address;
	socklen_t length;
	double elapsed;
	double start;
	int listen_fd;
	int use_tcp;
	char byte;
	ssize_t n;
	pid_t pid;
	int on = 1;
	int fd;
	int rc;

	if (argc != 2 || (strcmp(argv[1], "unix") && strcmp(argv[1], "tcp"))) {
		fprintf(stderr, "Usage: %s unix|tcp\n", argv[0]);
		return 1;
	}
	use_tcp = !strcmp(argv[1], "tcp");

	length = make_address(use_tcp, &address);

	listen_fd = socket(use_tcp ? AF_INET : AF_UNIX, SOCK_STREAM, 0);
	DIE(listen_fd < 0, "socket");

	if (use_tcp) {
		rc = setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &on,
				sizeof(on));
		DIE(rc < 0, "setsockopt");
	} else {
		unlink(SOCKET_PATH);
	}

	rc = bind(listen_fd, (struct sockaddr *)&address, length);
	DIE(rc < 0, "bind");

	rc = listen(listen_fd, 1);
	DIE(rc < 0, "listen");

	pid = fork();
	DIE(pid < 0, "fork");
	if (pid == 0) {
		close(listen_fd);
		client(use_tcp);
		return 0;
	}

	fd = accept(listen_fd, NULL, NULL);
	DIE(fd < 0, "accept");
	if (use_tcp)
		no_delay(fd);

	start = seconds();
	while (1) {
		n = recv(fd, &byte, 1, 0);
		DIE(n < 0, "recv");
		if (n == 0)
			break;
		n = send(fd, &byte, 1, 0);
		DIE(n < 0, "send");
	}
	elapsed = seconds() - start;

	wait(NULL);
	close(fd);
	close(listen_fd);
	if (!use_tcp)
		unlink(SOCKET_PATH);

	printf("%-4s socket: %d round trips in %.2f s, %.1f microseconds each\n",
	       argv[1], ROUNDS, elapsed, elapsed / ROUNDS * 1e6);

	return 0;
}
