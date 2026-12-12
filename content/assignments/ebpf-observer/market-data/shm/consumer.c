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

int main(void)
{
	int fd =
		shm_open(SHM_OBJECT_NAME, O_RDWR,
				 0666);
	if (fd < 0) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	void *ptr = mmap(NULL, sizeof(struct Info), PROT_READ | PROT_WRITE,
					 MAP_SHARED, fd, 0);
	if (ptr == MAP_FAILED) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	struct Info *info = (struct Info *)ptr;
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

		int r = map_set(&hmap, consumedValue.symbol, consumedValue.price);

		if (r == -1) {
			fprintf(stderr, "map_set failed\n");
			exit(1);
		}

		printf("[consumer]: Consumed %u.\n", counter++);
	}

	map_destroy(&hmap);
	close(fd);
	munmap(ptr, sizeof(struct Info));
	shm_unlink(SHM_OBJECT_NAME);

	return 0;
}
