#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <inttypes.h>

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

	int out_fd = open("updates.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);

	if (out_fd == -1) {
		perror("open");
		close(fd);
		return EXIT_FAILURE;
	}

	unsigned int counter = 0;
	HashMap hmap;

	if (map_init(&hmap, 10) < 0) {
		perror("map_init");
		close(fd);
		close(out_fd);
		return EXIT_FAILURE;
	}

	while (1) {
		PacketData batch[BATCH_SIZE];
		struct iovec iov[BATCH_SIZE];

		for (int i = 0; i < BATCH_SIZE; i++) {
			iov[i].iov_base = &batch[i];
			iov[i].iov_len = sizeof(PacketData);
		}

		ssize_t bytes = readv_fill(fd, iov, BATCH_SIZE);

		if (bytes == 0)
			break;

		if (bytes < 0) {
			perror("readv_fill");
			close(fd);
			close(out_fd);
			return EXIT_FAILURE;
		}

		if (bytes % sizeof(PacketData) != 0) {
			fprintf(stderr, "Incomplete packet received\n");
			close(fd);
			close(out_fd);
			return EXIT_FAILURE;
		}

		int count = bytes / sizeof(PacketData);

		struct timespec rec_timestamp;

		if (clock_gettime(CLOCK_MONOTONIC, &rec_timestamp) == -1) {
			perror("clock_gettime");
			close(fd);
			close(out_fd);
			return EXIT_FAILURE;
		}

		for (int i = 0; i < count; i++) {
			PacketData packet = batch[i];

			int64_t latency = calculate_latency(packet.timestamp, rec_timestamp);

			Element previous = map_get(&hmap, packet.symbol);

			if (previous.key == NULL && errno != ENOENT) {
				perror("map_get");
				close(fd);
				close(out_fd);
				return EXIT_FAILURE;
			}

			if (map_set(&hmap, packet.symbol, packet.price) < 0) {
				perror("map_set");
				close(fd);
				close(out_fd);
				return EXIT_FAILURE;
			}

			char log_entry[256];
			int len;

			if (previous.key == NULL) {
				len = snprintf(log_entry, sizeof(log_entry),
					"[ADDED] %s %u [latency: %lld ns]\n",
					packet.symbol, packet.price, (long long)latency);
			} else {
				len = snprintf(log_entry, sizeof(log_entry),
					"[UPDATE] %s %u -> %u [latency: %lld ns]\n",
					packet.symbol, previous.value, packet.price,
					(long long)latency);
			}

			if (write_all(out_fd, log_entry, len) < 0) {
				perror("write");
				close(fd);
				close(out_fd);
				return EXIT_FAILURE;
			}

			counter++;
			if (counter % SYNC_INTERVAL == 0) {
				if (fsync(out_fd) == -1) {
					perror("fsync");
					close(fd);
					close(out_fd);
					return EXIT_FAILURE;
				}
			}

			printf("[consumer]: Consumed %u.\n", counter);
		}
	}

	// final fsync in case buffer was not empty (for when SYNC_INTERVAL != 1)
	if (fsync(out_fd) == -1) {
		perror("fsync");
		close(fd);
		close(out_fd);
		return EXIT_FAILURE;
	}

	map_destroy(&hmap);
	close(fd);
	close(out_fd);
	return EXIT_SUCCESS;
}
