#ifndef __SHM_UTILS_H_
#define __SHM_UTILS_H_

#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>
#include <errno.h>

#define SHM_OBJECT_NAME "shm-object-name"
#define BUFFER_LIMIT 100
#define MAX_LINE_LEN 128

typedef struct packet {
	struct timespec timestamp;  // just in case it makes debugging/benchmarking easier
	unsigned int price;
	char symbol[7];
} PacketData;

struct Info {
	pthread_mutex_t mutex;
	pthread_cond_t cond;
	uint64_t nrProduced;
	uint64_t nrConsumed;
	PacketData packets[BUFFER_LIMIT];
	bool finished;
};

static inline int write_all(int fd, void *buffer, size_t length)
{
	char *p = (char *)buffer;
	size_t written = 0;

	while (written < length) {
		ssize_t n = write(fd, p + written, length - written);

		if (n < 0 && errno == EINTR)
			continue;

		if (n < 0)
			return -1;

		if (n == 0)
			return -1;

		written += (size_t)n;
	}

	return 1;
}

static inline int64_t calculate_latency(struct timespec sent, struct timespec received)
{
	return (int64_t)(received.tv_sec - sent.tv_sec) * 1000000000LL
		 + (received.tv_nsec - sent.tv_nsec);
}

#endif // __SHM_UTILS_H_
