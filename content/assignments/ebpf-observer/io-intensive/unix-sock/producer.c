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

	FILE *rd = fopen("../updates__10k.txt", "r");

	if (rd == NULL) {
		perror("fopen");
		close(server_fd);
		close(client_fd);
		unlink(SOCKET_PATH);
		return -1;
	}

	char line[MAX_LINE_LEN];
	unsigned int counter = 1;

	while (fgets(line, MAX_LINE_LEN, rd)) {
		PacketData packet;

		memset(&packet, 0, sizeof(packet));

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
			unlink(SOCKET_PATH);
			return -1;
		}
		packet.timestamp = timestamp;

		if (send_all(client_fd, &packet, sizeof(packet)) < 0) {
			perror("send");
			fclose(rd);
			close(client_fd);
			close(server_fd);
			unlink(SOCKET_PATH);
			return -1;
		}

		printf("[producer]: Produced %u.\n", counter);
		counter++;
	}

	shutdown(client_fd, SHUT_WR);
	fclose(rd);
	close(client_fd);
	close(server_fd);
	unlink(SOCKET_PATH);

	return 0;
}
