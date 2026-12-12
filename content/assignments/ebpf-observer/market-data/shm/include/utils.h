#ifndef __SHM_UTILS_H_
#define __SHM_UTILS_H_

#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>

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

#endif // __SHM_UTILS_H_
