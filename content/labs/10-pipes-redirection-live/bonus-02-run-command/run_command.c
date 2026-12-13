// SPDX-License-Identifier: BSD-3-Clause

/*
 * popen(), without the shell: the command is an array of arguments, and
 * goes to execvp() as it is.
 */

#include <sys/types.h>

#include "run_command.h"

int run_command(char *const argv[], const char *mode, pid_t *pid)
{
	/*
	 * TODO 1: check `mode`: it is "r" or "w". Create a pipe.
	 *
	 * For "r", the caller reads: you return the read end, and the write
	 * end becomes the standard output of the command.
	 * For "w", the caller writes: you return the write end, and the read
	 * end becomes the standard input of the command.
	 */

	/* TODO 2: create a child with fork(), and store its ID in *pid. */

	/*
	 * TODO 3: in the child: close the end that the caller keeps, put the
	 * other end on descriptor 0 or 1 with dup2(), close it, and run the
	 * command with execvp(argv[0], argv). If execvp() returns, print a
	 * message and call _exit(127).
	 */

	/*
	 * TODO 4: in the parent: close the end that the child uses, and
	 * return the other one.
	 */

	(void) argv;
	(void) mode;
	(void) pid;

	return -1;
}

int wait_command(int fd, pid_t pid)
{
	/*
	 * TODO 5: close `fd`, then wait for the command with waitpid().
	 * Return its exit status, or 128 + the signal number if a signal
	 * ended it, or -1 if waitpid() failed.
	 */

	(void) fd;
	(void) pid;

	return -1;
}
