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

	uint64_t count = 0;

	while (1) {
		uint32_t value;
		int result = recv_all(fd, &value, sizeof(value));

		if (result == 0)
			break;

		if (result < 0) {
			perror("recv");
			close(fd);
			return EXIT_FAILURE;
		}

		value = ntohl(value);
		volatile uint32_t processed = collatz_cpu_work(value);
		(void)processed;

		count++;
	}

	printf("[consumer]: Consumed %lu values.\n", (unsigned long)count);

	close(fd);
	return EXIT_SUCCESS;
}
