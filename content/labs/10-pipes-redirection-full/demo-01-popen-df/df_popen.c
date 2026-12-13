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

	/* Start the command, with its standard output in a pipe. */
	in = popen(command, "r");
	if (in == NULL) {
		perror("popen");
		return -1;
	}

	/* What the command prints is read like a file. */
	count = read_usage(in, &fullest);

	/*
	 * pclose() closes the pipe and waits for the command.  It returns
	 * what waitpid() would put in its status argument.
	 */
	status = pclose(in);
	if (status < 0) {
		perror("pclose");
		return -1;
	}
	if (!WIFEXITED(status)) {
		fprintf(stderr, "the command did not end by itself\n");
		return -1;
	}
	if (WEXITSTATUS(status) != 0) {
		fprintf(stderr, "the command failed, with exit status %d\n",
			WEXITSTATUS(status));
		return -1;
	}

	if (count <= 0) {
		fprintf(stderr, "no file system in the output\n");
		return -1;
	}

	printf("%d file systems; the fullest is %s, on %s: %d%% used\n",
	       count, fullest.filesystem, fullest.mount, fullest.percent);

	return 0;
}
