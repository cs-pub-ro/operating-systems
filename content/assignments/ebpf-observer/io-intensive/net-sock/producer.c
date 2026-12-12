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

		/* Timestamp the update just before handing it to the socket. */
		struct timespec timestamp;

		if (clock_gettime(CLOCK_MONOTONIC, &timestamp) == -1) {
			perror("clock_gettime");
			fclose(rd);
			close(client_fd);
			close(server_fd);
			return EXIT_FAILURE;
		}
		packet.timestamp = timestamp;

		if (send_all(client_fd, &packet, sizeof(packet)) < 0) {
			perror("send");
			close(client_fd);
			close(server_fd);
			return EXIT_FAILURE;
		}

		printf("[producer]: Produced %u.\n", counter);
		counter++;
	}

	fclose(rd);

	shutdown(client_fd, SHUT_WR);
	close(client_fd);
	close(server_fd);

	return EXIT_SUCCESS;
}
