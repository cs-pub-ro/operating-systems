#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "include/utils.h"

int main(void)
{
	int server_fd = socket(AF_INET, SOCK_STREAM, 0);

	if (server_fd < 0) {
		perror("socket");
		return EXIT_FAILURE;
	}

	int opt = 1;

	setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

	struct sockaddr_in addr = {0};

	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(PORT);

	if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		close(server_fd);
		return EXIT_FAILURE;
	}

	if (listen(server_fd, 1) < 0) {
		perror("listen");
		close(server_fd);
		return EXIT_FAILURE;
	}

	printf("[producer]: Waiting for consumer...\n");

	int client_fd = accept(server_fd, NULL, NULL);

	if (client_fd < 0) {
		perror("accept");
		close(server_fd);
		return EXIT_FAILURE;
	}

	for (uint32_t i = 0; i < MAX_VALUES_PRODUCED; ++i) {
		uint32_t computed = collatz_cpu_work(i);

		uint32_t value = htonl(computed);

		if (send_all(client_fd, &value, sizeof(value)) < 0) {
			perror("send");
			close(client_fd);
			close(server_fd);
			return EXIT_FAILURE;
		}
	}

	printf("[producer]: Produced %u values.\n", MAX_VALUES_PRODUCED);

	shutdown(client_fd, SHUT_WR);
	close(client_fd);
	close(server_fd);

	return EXIT_SUCCESS;
}
