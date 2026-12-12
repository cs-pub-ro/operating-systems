#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <arpa/inet.h>

#include "include/utils.h"
#include "../shared-libs/helper.h"

int main(void)
{
	int fd = socket(AF_UNIX, SOCK_STREAM, 0);

	if (fd < 0) {
		perror("socket");
		return -1;
	}

	struct sockaddr_un addr = {0};

	addr.sun_family = AF_UNIX;
	snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", SOCKET_PATH);

	if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("connect");
		close(fd);
		return -1;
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
			return -1;
		}

		if (map_set(&hmap, packet.symbol, packet.price) < 0) {
			perror("map_set");
			close(fd);
			return -1;
		}

		printf("[consumer]: Consumed %u.\n", counter);
		counter++;
	}

	map_destroy(&hmap);
	close(fd);

	return 0;
}
