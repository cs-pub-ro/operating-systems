#pragma once

#include <stdint.h>
#include <pthread.h>

#define SHM_OBJECT_NAME "shm-cpu-int"
#define MAX_VALUES_PRODUCED 50000
#define COLLATZ_BATCH 5000

struct ctl_block {
	pthread_mutex_t mutex;
	uint32_t produced_count;
	uint32_t consumed_count;
	int products[MAX_VALUES_PRODUCED];
};

uint32_t collatz_cpu_work(uint32_t seed);
