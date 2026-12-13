// SPDX-License-Identifier: BSD-3-Clause

/*
 * Run a command that goes on when the terminal it was started from is
 * closed, like nohup.
 *
 *     ./nohup <command> [arguments]...
 *
 * If the standard output is a terminal, it is redirected to nohup.out.
 */

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define OUTPUT	"nohup.out"

int main(int argc, char *argv[])
{
	int fd;

	if (argc < 2) {
		fprintf(stderr, "Usage: %s <command> [arguments]...\n",
			argv[0]);
		exit(EXIT_FAILURE);
	}

	/*
	 * A terminal that is closed takes nothing more.  A file, or a pipe,
	 * that the output was already sent to is left alone.
	 */
	if (isatty(STDOUT_FILENO)) {
		/* Appended: an earlier run may have left its output there. */
		fd = open(OUTPUT, O_WRONLY | O_CREAT | O_APPEND, 0600);
		if (fd < 0) {
			perror(OUTPUT);
			return 127;
		}

		fprintf(stderr, "%s: appending output to '%s'\n", argv[0],
			OUTPUT);

		if (dup2(fd, STDOUT_FILENO) < 0) {
			perror("dup2");
			return 127;
		}
		close(fd);
	}

	/* The standard error goes where the standard output goes. */
	if (isatty(STDERR_FILENO)) {
		if (dup2(STDOUT_FILENO, STDERR_FILENO) < 0)
			return 127;
	}

	/*
	 * SIGHUP is what the kernel sends when the terminal goes away, and
	 * it ends a process that does nothing about it.  A signal that is
	 * ignored stays ignored across exec().
	 */
	signal(SIGHUP, SIG_IGN);

	/* No fork(): this process becomes the command. */
	execvp(argv[1], argv + 1);

	perror(argv[1]);
	return 127;
}
