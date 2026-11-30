// SPDX-License-Identifier: BSD-3-Clause

/*
 * Two processes that talk through a pipe.  The sender writes the message to
 * one end; the receiver reads from the other.  With nothing to read, read()
 * waits: the kernel puts the receiver to sleep, and wakes it when the
 * message is there.
 */

#include <locale.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"
#include "three-ways.h"

static void sender(int fd)
{
	ssize_t n;

	sender_works();

	n = write(fd, MESSAGE, MESSAGE_SIZE);
	DIE(n < 0, "write");
	close(fd);
}

int main(void)
{
	char buffer[MESSAGE_SIZE];
	unsigned long tries = 0;
	int pipe_fds[2];
	double start;
	ssize_t n;
	pid_t pid;
	int rc;

	setlocale(LC_NUMERIC, "");

	rc = pipe(pipe_fds);
	DIE(rc < 0, "pipe");

	pid = fork();
	DIE(pid < 0, "fork");
	if (pid == 0) {
		close(pipe_fds[0]);
		sender(pipe_fds[1]);
		return 0;
	}
	close(pipe_fds[1]);

	/* One call.  It returns when there is something to return. */
	start = wall_seconds();
	n = read(pipe_fds[0], buffer, MESSAGE_SIZE);
	DIE(n < 0, "read");
	tries++;

	report("via_pipe", buffer, wall_seconds() - start, cpu_seconds(),
	       tries, "read call");

	close(pipe_fds[0]);
	wait(NULL);

	return 0;
}
