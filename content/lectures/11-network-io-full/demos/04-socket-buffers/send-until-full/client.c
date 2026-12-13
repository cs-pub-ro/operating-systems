// SPDX-License-Identifier: BSD-3-Clause

/*
 * A client that sends to a server that does not receive.
 *
 * It sends 1 MiB, 1024 bytes at a time, and prints the running total after
 * each send().  The total stops growing when the buffers are full: the
 * client is then asleep inside send(), until the server makes room.
 */

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#include "utils.h"

#define SOCKET_PATH	"full.socket"
#define CHUNK		1024
#define TOTAL		(1024 * 1024)

static char chunk[CHUNK];

static double seconds(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(void)
{
	struct sockaddr_un address;
	double longest = 0;
	double start;
	double took;
	long total = 0;
	ssize_t n;
	int fd;
	int rc;

	fd = socket(AF_UNIX, SOCK_STREAM, 0);
	DIE(fd < 0, "socket");

	memset(&address, 0, sizeof(address));
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, SOCKET_PATH);

	rc = connect(fd, (struct sockaddr *)&address, sizeof(address));
	DIE(rc < 0, "connect");
	printf("[client] PID %d, connected; sending %d bytes, %d at a time\n",
	       getpid(), TOTAL, CHUNK);

	while (total < TOTAL) {
		start = seconds();
		n = send(fd, chunk, CHUNK, 0);
		DIE(n < 0, "send");
		took = seconds() - start;
		if (took > longest)
			longest = took;

		total += n;
		printf("\r[client] %ld bytes sent", total);
		fflush(stdout);
	}

	printf("\n[client] done; the longest send() took %.2f s\n", longest);

	close(fd);

	return 0;
}
