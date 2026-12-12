#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <arpa/inet.h>
#include <fcntl.h>

#include "include/utils.h"
#include "../shared-libs/helper.h"


#define SYNC_INTERVAL 1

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

	int out_fd = open("updates.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);

	if (out_fd == -1) {
		perror("open");
		close(fd);
		return -1;
	}


	unsigned int counter = 0;
	HashMap hmap;

	if (map_init(&hmap, 10) < 0) {
		perror("map_init");
		close(fd);
		close(out_fd);
		return -1;
	}

	while (1) {
		PacketData packet;
		int result = recv_all(fd, &packet, sizeof(PacketData));

		if (result == 0)
			break;

		if (result < 0) {
			perror("recv");
			close(fd);
			close(out_fd);
			return -1;
		}

				struct timespec rec_timestamp;
		if (clock_gettime(CLOCK_MONOTONIC, &rec_timestamp) == -1) {
			perror("clock_gettime");
			return -1;
		}

		int64_t latency = calculate_latency(packet.timestamp, rec_timestamp);

		Element previous = map_get(&hmap, packet.symbol);

		if (previous.key == NULL && errno != ENOENT) {
			perror("map_get");
			close(fd);
			close(out_fd);
			return -1;
		}

		if (map_set(&hmap, packet.symbol, packet.price) < 0) {
			perror("map_set");
			close(fd);
			close(out_fd);
			return -1;
		}

		char log_entry[256];
		int len;

		if (previous.key == NULL) {  // first time the element
			len = snprintf(log_entry, sizeof(log_entry),
				"[ADDED] %s %u [latency: %lld ns]\n",
				packet.symbol, packet.price, (long long)latency);
		} else {
			len = snprintf(log_entry, sizeof(log_entry),
				"[UPDATE] %s %u -> %u [latency: %lld ns]\n",
				packet.symbol, previous.value, packet.price, (long long)latency);
		}

		if (write_all(out_fd, log_entry, len) < 0) {
			perror("write");
			close(fd);
			close(out_fd);
			return -1;
		}

		counter++;
		if (counter % SYNC_INTERVAL == 0) {
			if (fsync(out_fd) == -1) {
				perror("fsync");
				close(fd);
				close(out_fd);
				return -1;
			}
		}

		printf("[consumer]: Consumed %u.\n", counter);
	}

	// final fsync in case buffer was not empty (for when SYNC_INTERVAL != 1)
	if (fsync(out_fd) == -1) {
		perror("fsync");
		close(fd);
		close(out_fd);
		return -1;
	}

	map_destroy(&hmap);
	close(fd);
	close(out_fd);

	return 0;
}
