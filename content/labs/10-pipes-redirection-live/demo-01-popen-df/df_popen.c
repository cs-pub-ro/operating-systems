// SPDX-License-Identifier: BSD-3-Clause

/*
 * Find the fullest file system, by running `df -P` and reading what it
 * prints: popen() and pclose().
 *
 *     ./df_popen [command]
 *
 * The command is a line for the shell.  Without one, it is "df -P".
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

#include "usage.h"

int main(int argc, char *argv[])
{
	const char *command = "df -P";
	struct usage fullest;
	FILE *in;
	int count;
	int status;

	if (argc > 2) {
		fprintf(stderr, "Usage: %s [command]\n", argv[0]);
		exit(EXIT_FAILURE);
	}
	if (argc == 2)
		command = argv[1];

	/*
	 * TODO 1: start `command` with popen(), for reading, and check the
	 * result.
	 *
	 * Until you do, the program reads its own standard input. Try it:
	 *
	 *     df -P | ./df_popen
	 */
	fprintf(stderr, "not running '%s' yet: reading the standard input\n",
		command);
	in = stdin;

	/* What the command prints is read like a file. */
	count = read_usage(in, &fullest);

	/*
	 * TODO 2: close `in` with pclose(), not with fclose(), and keep what
	 * it returns in `status`. pclose() also waits for the command.
	 */
	status = 0;

	/*
	 * TODO 3: check `status`. It is -1 if pclose() failed. Otherwise it
	 * is what waitpid() gives: use WIFEXITED() and WEXITSTATUS(). If the
	 * command did not exit with status 0, print a message that includes
	 * the status and return -1.
	 */
	if (status != 0)
		return -1;

	if (count <= 0) {
		fprintf(stderr, "no file system in the output\n");
		return -1;
	}

	printf("%d file systems; the fullest is %s, on %s: %d%% used\n",
	       count, fullest.filesystem, fullest.mount, fullest.percent);

	return 0;
}
