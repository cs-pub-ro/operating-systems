#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "include/utils.h"

int main(void)
{
	int fd = shm_open(SHM_OBJECT_NAME, O_RDWR,
				 0666);

	if (fd < 0) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	void *ptr = mmap(NULL, sizeof(struct ctl_block), PROT_READ | PROT_WRITE,
					 MAP_SHARED, fd, 0);

	if (ptr == NULL) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	struct ctl_block *cb = (struct ctl_block *)ptr;

	while (1) {
		volatile uint32_t processed = 0;
		uint8_t value_read = 0;

		pthread_mutex_lock(&cb->mutex);

		if (cb->produced_count > cb->consumed_count) {
			processed = cb->products[cb->consumed_count++];
			value_read = 1;

			if (cb->consumed_count == MAX_VALUES_PRODUCED) {
				pthread_mutex_unlock(&cb->mutex);
				break;
			}
		}

		pthread_mutex_unlock(&cb->mutex);

		if (value_read)
			processed = collatz_cpu_work(processed);
	}

	printf("[consumer]: Consumed %u values.\n", cb->consumed_count);

	close(fd);
	munmap(ptr, sizeof(struct ctl_block));
	shm_unlink(SHM_OBJECT_NAME);

	return 0;
}
