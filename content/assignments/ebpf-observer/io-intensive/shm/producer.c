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

int main(void)
{
	int fd =
		shm_open(SHM_OBJECT_NAME, O_CREAT | O_RDWR,
				 0666);
	if (fd < 0) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	if (ftruncate(fd, sizeof(struct Info)) == -1) {
		perror("ftruncate");
		close(fd);
		exit(EXIT_FAILURE);
	}

	void *ptr = mmap(NULL, sizeof(struct Info), PROT_READ | PROT_WRITE,
					 MAP_SHARED, fd, 0);
	if (ptr == MAP_FAILED) {
		fprintf(stderr, "[%s:%d]: mmap failed", __func__, __LINE__);
		exit(1);
	}

	memset(ptr, 0, sizeof(struct Info));

	struct Info *info = (struct Info *)ptr;
	pthread_mutexattr_t attr;

	pthread_mutexattr_init(&attr);
	pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);

	pthread_mutex_init(&info->mutex, &attr);
	pthread_mutexattr_destroy(&attr);

	pthread_condattr_t condattr;

	pthread_condattr_init(&condattr);

	pthread_condattr_setpshared(&condattr, PTHREAD_PROCESS_SHARED);
	pthread_cond_init(&info->cond, &condattr);
	pthread_condattr_destroy(&condattr);

	FILE *rd = fopen("../updates__10k.txt", "rt");

	if (rd == NULL) {
		fprintf(stderr, "error in  opening file\n");
		exit(1);
	}

	char line[MAX_LINE_LEN];
	unsigned int counter = 1;

	while (fgets(line, MAX_LINE_LEN, rd)) {
		PacketData packet;
		int i = 0;

		while (line[i] != ' ') {
			packet.symbol[i] = line[i];
			i++;
		}

		packet.symbol[i] = '\0';
		char number[33];
		int j = 0;

		while (line[i] != '\n') {
			number[j] = line[i];
			j++;
			i++;
		}
		number[j] = '\0';
		packet.price = atoi(number);

		struct timespec timestamp;

		if (clock_gettime(CLOCK_MONOTONIC, &timestamp) == -1) {
			perror("clock_gettime");
			fclose(rd);
			exit(1);
		}
		packet.timestamp = timestamp;

		pthread_mutex_lock(&info->mutex);

		// waiting while the buffer is full
		while (info->nrProduced - info->nrConsumed == BUFFER_LIMIT)
			pthread_cond_wait(&info->cond, &info->mutex);

		info->packets[info->nrProduced % BUFFER_LIMIT] = packet;
		info->nrProduced++;
		pthread_cond_signal(&info->cond);

		pthread_mutex_unlock(&info->mutex);

		printf("[producer]: Produced %u.\n", counter);
		counter++;
	}

	pthread_mutex_lock(&info->mutex);

	info->finished = true;
	pthread_cond_signal(&info->cond);

	pthread_mutex_unlock(&info->mutex);

	fclose(rd);
	close(fd);
	munmap(ptr, sizeof(struct Info));

	return 0;
}
