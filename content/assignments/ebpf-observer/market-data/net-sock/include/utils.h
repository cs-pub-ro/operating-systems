#ifndef __NET_SOCK_UTILS_H_
#define __NET_SOCK_UTILS_H_

#include <stdint.h>
#include <stddef.h>
#include <sys/socket.h>
#include <errno.h>
#include <time.h>

#define IP "127.0.0.1"
#define PORT 12026
#define MAX_VALUES_PRODUCED 10000
#define MAX_LINE_LEN 128

#pragma pack(push, 1)
typedef struct packet {
	char symbol[7];
	unsigned int price;
	struct timespec timestamp;
} PacketData;
#pragma pack(pop)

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
