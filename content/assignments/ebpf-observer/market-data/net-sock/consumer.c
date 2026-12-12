#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "include/utils.h"
#include "../shared-libs/helper.h"

int main(void)
{
	int fd = socket(AF_INET, SOCK_STREAM, 0);

	if (fd < 0) {
		perror("socket");
		return EXIT_FAILURE;
	}

	struct sockaddr_in addr = {0};

	addr.sin_family = AF_INET;
	addr.sin_port = htons(PORT);

	if (inet_pton(AF_INET, IP, &addr.sin_addr) != 1) {
		fprintf(stderr, "Invalid server address\n");
		close(fd);
		return EXIT_FAILURE;
	}

	if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("connect");
		close(fd);
		return EXIT_FAILURE;
	}

	unsigned int counter = 0;
	HashMap hmap;

	if (map_init(&hmap, 10) < 0) {
		perror("map_init");
		close(fd);
		return EXIT_FAILURE;
	}

	while (1) {
		PacketData packet;
		int result = recv_all(fd, &packet, sizeof(PacketData));

		if (result == 0)
			break;

		if (result < 0) {
			perror("recv");
			close(fd);
			return EXIT_FAILURE;
		}

		if (map_set(&hmap, packet.symbol, packet.price) < 0) {
			perror("map_set");
			close(fd);
			return EXIT_FAILURE;
		}

		printf("[consumer]: Consumed %u.\n", counter);
		counter++;
	}

	map_destroy(&hmap);
	close(fd);
	return EXIT_SUCCESS;
}
