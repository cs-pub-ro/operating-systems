#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <arpa/inet.h>

#include "include/utils.h"

int main(void)
{
	int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

	if (server_fd < 0) {
		perror("socket");
		return -1;
	}

	struct sockaddr_un addr = {0};

	addr.sun_family = AF_UNIX;
	snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", SOCKET_PATH);

	unlink(SOCKET_PATH);

	if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		close(server_fd);
		return -1;
	}

	if (listen(server_fd, 1) < 0) {
		perror("listen");
		close(server_fd);
		unlink(SOCKET_PATH);
		return -1;
	}

	printf("[producer]: Waiting for consumer...\n");

	int client_fd = accept(server_fd, NULL, NULL);

	if (client_fd < 0) {
		perror("accept");
		close(server_fd);
		unlink(SOCKET_PATH);
		return -1;
	}

	uint32_t values[MAX_VALUES_PRODUCED];
	struct iovec iov[MAX_VALUES_PRODUCED];

	for (uint32_t i = 0; i < MAX_VALUES_PRODUCED; ++i) {
		uint32_t computed = collatz_cpu_work(i);

		values[i] = htonl(computed);

		iov[i].iov_base = &values[i];
		iov[i].iov_len = sizeof(values[i]);
	}

	if (send_all_iov(client_fd, iov, MAX_VALUES_PRODUCED) < 0) {
		perror("writev");
		close(client_fd);
		close(server_fd);
		unlink(SOCKET_PATH);
		return EXIT_FAILURE;
	}

	printf("[producer]: Produced %u values.\n", MAX_VALUES_PRODUCED);

	shutdown(client_fd, SHUT_WR);
	close(client_fd);
	close(server_fd);
	unlink(SOCKET_PATH);

	return 0;
}
