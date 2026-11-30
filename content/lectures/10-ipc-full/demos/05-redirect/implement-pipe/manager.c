// SPDX-License-Identifier: BSD-3-Clause

/*
 * What a shell does for "./writer | ./reader": make a pipe, make two
 * children, point the standard output of one and the standard input of the
 * other at the pipe, and run the two programs.
 *
 * The steps are reported on the standard error.
 */

#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"

#define READ_END	0
#define WRITE_END	1

/*
 * Make a child, connect its descriptor `to` to the pipe end `end`, close
 * every other descriptor of the pipe, and run `program` in it.
 */
static pid_t spawn(const char *program, int pipe_fds[2], int end, int to)
{
	pid_t pid;
	int rc;

	pid = fork();
	DIE(pid < 0, "fork");
	if (pid > 0)
		return pid;

	fprintf(stderr, "[%s %d] dup2(%d, %d), close(%d), close(%d), exec\n",
		program, getpid(), pipe_fds[end], to, pipe_fds[READ_END],
		pipe_fds[WRITE_END]);

	rc = dup2(pipe_fds[end], to);
	DIE(rc < 0, "dup2");

	/* Entry `to` leads to the pipe now; the two original ones must go. */
	close(pipe_fds[READ_END]);
	close(pipe_fds[WRITE_END]);

	execl(program, program, NULL);
	DIE(1, "execl");

	return -1;
}

int main(void)
{
	pid_t writer_pid, reader_pid;
	int pipe_fds[2];
	int rc;

	rc = pipe(pipe_fds);
	DIE(rc < 0, "pipe");
	fprintf(stderr, "[manager %d] pipe() = read end %d, write end %d\n",
		getpid(), pipe_fds[READ_END], pipe_fds[WRITE_END]);

	writer_pid = spawn("./writer", pipe_fds, WRITE_END, 1);
	reader_pid = spawn("./reader", pipe_fds, READ_END, 0);

	/*
	 * The manager does not use the pipe.  If it kept the write end, the
	 * reader would never see the end of the data.
	 */
	close(pipe_fds[READ_END]);
	close(pipe_fds[WRITE_END]);

	waitpid(writer_pid, NULL, 0);
	waitpid(reader_pid, NULL, 0);
	fprintf(stderr, "[manager %d] both children ended\n", getpid());

	return 0;
}
