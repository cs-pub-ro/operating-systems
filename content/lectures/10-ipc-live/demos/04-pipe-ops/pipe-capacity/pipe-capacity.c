// SPDX-License-Identifier: BSD-3-Clause

/*
 * How much a pipe holds, and what a writer does when it is full.
 *
 * First the pipe is filled with nobody reading, by writes that are told not
 * to wait.  Then one more write is made, allowed to wait, while a child
 * takes some of the data out a second later.
 */

#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "utils.h"

#define CHUNK	4096

static char chunk[CHUNK];

static double seconds(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

static int waiting_bytes(int fd)
{
	int count;
	int rc;

	rc = ioctl(fd, FIONREAD, &count);
	DIE(rc < 0, "ioctl");

	return count;
}

int main(void)
{
	int pipe_fds[2];
	long total = 0;
	int writes = 0;
	double start;
	ssize_t n;
	pid_t pid;
	int flags;
	int rc;

	setvbuf(stdout, NULL, _IOLBF, 0);

	rc = pipe(pipe_fds);
	DIE(rc < 0, "pipe");
	printf("pipe() = read end %d, write end %d\n", pipe_fds[0],
	       pipe_fds[1]);
	printf("fcntl(%d, F_GETPIPE_SZ) = %d: the size of the buffer\n",
	       pipe_fds[1], fcntl(pipe_fds[1], F_GETPIPE_SZ));

	printf("\n1. nobody reads; write %d bytes at a time, without waiting\n",
	       CHUNK);

	/* With O_NONBLOCK, a write that would have to wait fails instead. */
	flags = fcntl(pipe_fds[1], F_GETFL);
	rc = fcntl(pipe_fds[1], F_SETFL, flags | O_NONBLOCK);
	DIE(rc < 0, "fcntl");

	while (1) {
		n = write(pipe_fds[1], chunk, CHUNK);
		if (n < 0)
			break;
		total += n;
		writes++;
	}
	printf("   %d writes went through: %ld bytes\n", writes, total);
	printf("   write(%d) = -1: %s\n", pipe_fds[1], strerror(errno));
	printf("   ioctl(%d, FIONREAD): %d bytes wait in the pipe\n",
	       pipe_fds[0], waiting_bytes(pipe_fds[0]));

	printf("\n2. the same write, allowed to wait; a child reads %d bytes after a second\n",
	       CHUNK);

	rc = fcntl(pipe_fds[1], F_SETFL, flags);
	DIE(rc < 0, "fcntl");
	fflush(stdout);

	pid = fork();
	DIE(pid < 0, "fork");
	if (pid == 0) {
		sleep(1);
		n = read(pipe_fds[0], chunk, CHUNK);
		DIE(n < 0, "read");
		return 0;
	}

	/* The pipe is full: this call sleeps until there is room. */
	start = seconds();
	n = write(pipe_fds[1], chunk, CHUNK);
	DIE(n < 0, "write");
	printf("   write(%d) = %zd, after %.2f s\n", pipe_fds[1], n,
	       seconds() - start);

	wait(NULL);

	return 0;
}
