#ifndef __NET_SOCK_UTILS_H_
#define __NET_SOCK_UTILS_H_

#include <stdint.h>
#include <stddef.h>
#include <sys/socket.h>
#include <errno.h>

#define IP "127.0.0.1"
#define PORT 12026
#define MAX_VALUES_PRODUCED 10000
#define COLLATZ_BATCH 3000

static inline uint32_t collatz_cpu_work(uint32_t seed)
{
	uint32_t total_steps = 0;

	for (uint32_t offset = 1; offset <= COLLATZ_BATCH; ++offset) {
		uint64_t n = (uint64_t)seed + offset + 100000;

		while (n > 1) {
			if (n % 2 == 0)
				n /= 2;
			else
				n = 3 * n + 1;
			total_steps++;
		}
	}

	return total_steps;
}

static inline int send_all(int fd, const void *buffer, size_t length)
{
	const char *p = (const char *)buffer;

	while (length > 0) {
		ssize_t n = send(fd, p, length, 0);

		if (n < 0 && errno == EINTR)
			continue;

		if (n <= 0)
			return -1;

		p += n;
		length -= (size_t)n;
	}

	return 0;
}

static inline int recv_all(int fd, void *buffer, size_t length)
{
	char *p = (char *)buffer;
	size_t received = 0;

	while (received < length) {
		ssize_t n = recv(fd, p + received, length - received, 0);

		if (n < 0 && errno == EINTR)
			continue;

		if (n < 0)
			return -1;

		if (n == 0)
			return received == 0 ? 0 : -1;

		received += (size_t)n;
	}

	return 1;
}

#endif // __NET_SOCK_UTILS_H_
