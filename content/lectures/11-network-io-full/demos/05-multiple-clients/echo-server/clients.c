// SPDX-License-Identifier: BSD-3-Clause

/*
 * Many clients at once, for the echo server.
 *
 * The program starts a number of threads, 20 unless told otherwise.  Each
 * one connects to the server on this machine, sends one message, waits for
 * it to come back and closes the connection.  The program prints how long
 * it took until every client had its answer, and how long the unluckiest
 * client waited.
 *
 *     ./clients [number-of-clients]
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include "utils.h"

#define PORT		4242
#define MAX_CLIENTS	1000

static double waited[MAX_CLIENTS];

static double seconds(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void *client(void *arg)
{
	struct sockaddr_in address;
	long id = (long)arg;
	char buffer[16];
	double start;
	ssize_t n;
	int fd;
	int rc;

	start = seconds();

	fd = socket(AF_INET, SOCK_STREAM, 0);
	DIE(fd < 0, "socket");

	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons(PORT);
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

	rc = connect(fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "connect");

	n = send(fd, "hello\n", 6, 0);
	DIE(n < 0, "send");

	n = recv(fd, buffer, sizeof(buffer), 0);
	DIE(n < 0, "recv");

	close(fd);

	waited[id] = seconds() - start;

	return NULL;
}

int main(int argc, char *argv[])
{
	pthread_t threads[MAX_CLIENTS];
	long count = 20;
	double longest = 0;
	double start;
	long i;
	int rc;

	if (argc > 1)
		count = atol(argv[1]);
	if (count < 1 || count > MAX_CLIENTS) {
		fprintf(stderr, "Usage: %s [number-of-clients, at most %d]\n",
			argv[0], MAX_CLIENTS);
		return 1;
	}

	start = seconds();

	for (i = 0; i < count; i++) {
		rc = pthread_create(&threads[i], NULL, client, (void *)i);
		DIE(rc != 0, "pthread_create");
	}

	for (i = 0; i < count; i++) {
		pthread_join(threads[i], NULL);
		if (waited[i] > longest)
			longest = waited[i];
	}

	printf("%ld clients, one message each: all answered after %.2f s\n",
	       count, seconds() - start);
	printf("the client that waited longest waited %.2f s\n", longest);

	return 0;
}
