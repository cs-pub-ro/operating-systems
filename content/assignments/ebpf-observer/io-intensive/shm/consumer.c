#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <sys/user.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "include/utils.h"
#include "../shared-libs/helper.h"


#define SYNC_INTERVAL 1

int main(void)
{
	int fd =
		shm_open(SHM_OBJECT_NAME, O_RDWR,
				 0666);
	if (fd < 0) {
		fprintf(stderr, "[%s:%d]: shm_open failed", __func__, __LINE__);
		exit(1);
	}

	void *ptr = mmap(NULL, sizeof(struct Info), PROT_READ | PROT_WRITE,
					 MAP_SHARED, fd, 0);
	if (ptr == MAP_FAILED) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	struct Info *info = (struct Info *)ptr;

	int out_fd = open("updates.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);

	if (out_fd == -1) {
		fprintf(stderr, "[%s:%d]: open failed", __func__, __LINE__);
		close(fd);
		exit(1);
	}

	HashMap hmap;
	unsigned int counter = 0;

	if (map_init(&hmap, 5)) {
		fprintf(stderr, "map_init failed\n");
		exit(1);
	}

	while (1) {
		PacketData consumedValue;

		pthread_mutex_lock(&info->mutex);

		// waiting while the buffer is empty
		while (info->nrConsumed == info->nrProduced && !info->finished)
			pthread_cond_wait(&info->cond, &info->mutex);

		if (info->nrConsumed == info->nrProduced && info->finished) {
			pthread_mutex_unlock(&info->mutex);
			break;
		}

		consumedValue = info->packets[info->nrConsumed % BUFFER_LIMIT];
		info->nrConsumed++;
		pthread_cond_signal(&info->cond);

		pthread_mutex_unlock(&info->mutex);

		struct timespec rec_timestamp;

		if (clock_gettime(CLOCK_MONOTONIC, &rec_timestamp) == -1) {
			perror("clock_gettime");
			return EXIT_FAILURE;
		}

		Element previous = map_get(&hmap, consumedValue.symbol);

		if (previous.key == NULL && errno != ENOENT) {
			perror("map_get");
			close(fd);
			close(out_fd);
			return EXIT_FAILURE;
		}

		int r = map_set(&hmap, consumedValue.symbol, consumedValue.price);

		if (r == -1) {
			fprintf(stderr, "map_set failed\n");
			exit(1);
		}

		int64_t latency = calculate_latency(consumedValue.timestamp, rec_timestamp);

		char log_entry[256];
		int len;

		if (previous.key == NULL) {  // first time the element
			len = snprintf(log_entry, sizeof(log_entry),
				"[ADDED] %s %u [latency: %lld ns]\n",
				consumedValue.symbol, consumedValue.price, (long long)latency);
		} else {
			len = snprintf(log_entry, sizeof(log_entry),
				"[UPDATE] %s %u -> %u [latency: %lld ns]\n",
				consumedValue.symbol, previous.value,
				consumedValue.price, (long long)latency);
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
	munmap(ptr, sizeof(struct Info));
	shm_unlink(SHM_OBJECT_NAME);

	return 0;
}
