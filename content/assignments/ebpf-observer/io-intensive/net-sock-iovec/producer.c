#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>

#include "include/utils.h"

static int send_batch(int fd, PacketData *batch, int count)
{
	struct iovec iov[BATCH_SIZE];

	for (int i = 0; i < count; i++) {
		// need this to realign the pointers from a packed structure
		struct timespec timestamp;

		if (clock_gettime(CLOCK_MONOTONIC, &timestamp) == -1)
			return -1;

		batch[i].timestamp = timestamp;

		iov[i].iov_base = &batch[i];
		iov[i].iov_len = sizeof(PacketData);
	}

	return writev_all(fd, iov, count);
}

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

	FILE *rd = fopen("../updates__10k.txt", "r");

	if (rd == NULL) {
		perror("fopen");
		close(server_fd);
		return EXIT_FAILURE;
	}

	char line[MAX_LINE_LEN];
	unsigned int counter = 0;

	PacketData batch[BATCH_SIZE];
	int batch_count = 0;

	while (fgets(line, MAX_LINE_LEN, rd)) {
		PacketData packet;
		int i = 0;

		while (line[i] != ' ') {
			packet.symbol[i] = line[i];
			i++;
		}

		packet.symbol[i] = '\0';
		char number[33];
		int j = 0;

		while (line[i] != '\n') {
			number[j] = line[i];
			j++;
			i++;
		}
		number[j] = '\0';
		packet.price = atoi(number);

		batch[batch_count] = packet;
		batch_count++;

		if (batch_count == BATCH_SIZE) {
			if (send_batch(client_fd, batch, batch_count) < 0) {
				perror("send_batch");
				fclose(rd);
				close(client_fd);
				close(server_fd);
				return EXIT_FAILURE;
			}

			batch_count = 0;
		}

		printf("[producer]: Produced %u.\n", counter);
		counter++;
	}

	if (batch_count > 0) {
		if (send_batch(client_fd, batch, batch_count) < 0) {
			perror("send_batch");
			fclose(rd);
			close(client_fd);
			close(server_fd);
			return EXIT_FAILURE;
		}
	}

	fclose(rd);

	shutdown(client_fd, SHUT_WR);
	close(client_fd);
	close(server_fd);

	return EXIT_SUCCESS;
}
