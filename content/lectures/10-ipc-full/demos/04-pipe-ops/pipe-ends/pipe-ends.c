// SPDX-License-Identifier: BSD-3-Clause

/*
 * What a pipe does when one of its ends goes away.
 *
 * 1. Every write end is closed: the reader gets what is left, then 0.
 * 2. The reader forgot to close its own copy of the write end: there is no
 *    0, and the reader waits for ever.
 * 3. Every read end is closed: the writer is refused, or killed.
 *
 * In the first two scenarios the parent writes and the child reads.
 */

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"

static const char message[] = "abc";

/* Read until read() returns 0, printing every call. */
static void read_all(int fd)
{
	char buffer[16];
	ssize_t n;

	while (1) {
		n = read(fd, buffer, sizeof(buffer) - 1);
		DIE(n < 0, "read");
		if (n == 0)
			break;
		buffer[n] = '\0';
		printf("   [reader] read(%d) = %zd: %s\n", fd, n, buffer);
	}
	printf("   [reader] read(%d) = 0: every write end is closed\n", fd);
}

/* The parent writes and closes; the child may or may not close its copy. */
static void writer_closes(int reader_closes_write_end)
{
	int pipe_fds[2];
	int status;
	ssize_t n;
	pid_t pid;
	int rc;
	int i;

	rc = pipe(pipe_fds);
	DIE(rc < 0, "pipe");

	pid = fork();
	DIE(pid < 0, "fork");
	if (pid == 0) {
		if (reader_closes_write_end)
			close(pipe_fds[1]);
		read_all(pipe_fds[0]);
		exit(EXIT_SUCCESS);
	}
	close(pipe_fds[0]);

	n = write(pipe_fds[1], message, strlen(message));
	DIE(n < 0, "write");
	close(pipe_fds[1]);
	printf("   [writer] write(%d) = %zd, close(%d)\n", pipe_fds[1], n,
	       pipe_fds[1]);

	/* Give the reader two seconds to finish, then stop waiting for it. */
	for (i = 0; i < 20; i++) {
		if (waitpid(pid, &status, WNOHANG) == pid)
			return;
		usleep(100 * 1000);
	}
	printf("   [reader] read(%d) ... still waiting after 2 seconds\n",
	       pipe_fds[0]);
	kill(pid, SIGKILL);
	waitpid(pid, &status, 0);
}

/* The read end is closed before anybody writes; then a child writes. */
static void reader_closes(int ignore_sigpipe)
{
	int pipe_fds[2];
	int status;
	ssize_t n;
	pid_t pid;
	int rc;

	rc = pipe(pipe_fds);
	DIE(rc < 0, "pipe");

	/* The only read end there is.  From here on the pipe has no reader. */
	close(pipe_fds[0]);

	/* The writer is a child here, so that it can die without ending us. */
	pid = fork();
	DIE(pid < 0, "fork");
	if (pid == 0) {
		if (ignore_sigpipe)
			signal(SIGPIPE, SIG_IGN);
		n = write(pipe_fds[1], message, strlen(message));
		if (n < 0)
			printf("   [writer] write(%d) = -1: %s\n", pipe_fds[1],
			       strerror(errno));
		exit(EXIT_SUCCESS);
	}
	close(pipe_fds[1]);

	waitpid(pid, &status, 0);
	if (WIFSIGNALED(status))
		printf("   [writer] killed by signal %d: %s\n",
		       WTERMSIG(status), strsignal(WTERMSIG(status)));
}

int main(void)
{
	setvbuf(stdout, NULL, _IOLBF, 0);

	printf("1. the writer closes its end\n");
	writer_closes(1);

	printf("2. the same, but the reader kept its copy of the write end\n");
	writer_closes(0);

	printf("3. nobody has the read end open, and the writer writes\n");
	reader_closes(0);

	printf("4. the same, with SIGPIPE ignored\n");
	reader_closes(1);

	return 0;
}
