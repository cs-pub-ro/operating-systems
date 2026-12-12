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

	uint32_t values[MAX_VALUES_PRODUCED];
	struct iovec iov[MAX_VALUES_PRODUCED];

	for (uint32_t i = 0; i < MAX_VALUES_PRODUCED; ++i) {
		iov[i].iov_base = &values[i];
		iov[i].iov_len = sizeof(values[i]);
	}

	if (recv_all_iov(fd, iov, MAX_VALUES_PRODUCED) <= 0) {
		perror("readv");
		close(fd);
		return EXIT_FAILURE;
	}

	uint64_t count = 0;

	for (uint32_t i = 0; i < MAX_VALUES_PRODUCED; ++i) {
		uint32_t value = ntohl(values[i]);
		volatile uint32_t processed = collatz_cpu_work(value);
		(void)processed;
		count++;
	}

	printf("[consumer]: Consumed %lu values.\n", (unsigned long)count);

	close(fd);

	return 0;
}
