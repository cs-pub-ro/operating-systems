// SPDX-License-Identifier: BSD-3-Clause

/*
 * Run a command that goes on when the terminal it was started from is
 * closed, like nohup.
 *
 *     ./nohup <command> [arguments]...
 *
 * If the standard output is a terminal, it is redirected to nohup.out.
 */

#include <stdio.h>
#include <stdlib.h>

#define OUTPUT	"nohup.out"

int main(int argc, char *argv[])
{
	if (argc < 2) {
		fprintf(stderr, "Usage: %s <command> [arguments]...\n",
			argv[0]);
		exit(EXIT_FAILURE);
	}

	/*
	 * TODO 1: if the standard output is a terminal (isatty()), open the
	 * file OUTPUT for appending, creating it if needed, and make it the
	 * standard output with dup2(). Print a message on the standard error
	 * that says where the output goes. If the standard output is not a
	 * terminal, leave it as it is.
	 */

	/*
	 * TODO 2: if the standard error is a terminal, make it a copy of the
	 * standard output, with dup2().
	 */

	/* TODO 3: ignore SIGHUP: signal(SIGHUP, SIG_IGN). */

	/*
	 * TODO 4: run the command with execvp(), without fork(): the command
	 * is argv[1] and its argument array starts at argv + 1. If execvp()
	 * returns, print a message and return 127.
	 */

	fprintf(stderr, "%s: not run yet (the output would go to %s)\n",
		argv[1], OUTPUT);

	return 127;
}
