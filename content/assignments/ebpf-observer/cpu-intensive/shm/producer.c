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
	int fd = shm_open(SHM_OBJECT_NAME, O_CREAT | O_RDWR,
				 0666);

	if (fd < 0) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	if (ftruncate(fd, sizeof(struct ctl_block)) == -1) {
		perror("ftruncate");
		close(fd);
		exit(EXIT_FAILURE);
	}

	void *ptr = mmap(NULL, sizeof(struct ctl_block), PROT_READ | PROT_WRITE,
					 MAP_SHARED, fd, 0);

	if (ptr == NULL) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	memset(ptr, 0, sizeof(struct ctl_block));

	struct ctl_block *cb = (struct ctl_block *)ptr;

	pthread_mutex_init(&cb->mutex, NULL);

	for (uint32_t i = 0; i < MAX_VALUES_PRODUCED; ++i) {
		uint32_t computed = collatz_cpu_work(i);

		pthread_mutex_lock(&cb->mutex);
		cb->products[cb->produced_count++] = computed;
		pthread_mutex_unlock(&cb->mutex);
	}

	printf("[producer]: Produced %u values.\n", MAX_VALUES_PRODUCED);

	close(fd);
	munmap(ptr, sizeof(struct ctl_block));

	return 0;
}
