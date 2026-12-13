// SPDX-License-Identifier: BSD-3-Clause

/*
 * Count the lines of a file by running `wc -l`, with popen(): the name of
 * the file is pasted into a line that a shell reads.
 *
 *     ./lines_popen <file>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
	char command[4096];
	char answer[64] = "";
	FILE *in;

	if (argc != 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	snprintf(command, sizeof(command), "wc -l %s", argv[1]);

	in = popen(command, "r");
	if (in == NULL) {
		perror("popen");
		return -1;
	}

	if (fgets(answer, sizeof(answer), in) == NULL)
		answer[0] = '\0';

	if (pclose(in) != 0) {
		fprintf(stderr, "the command failed: %s\n", command);
		return -1;
	}

	printf("%ld lines (wc printed: %s)\n", atol(answer),
	       strtok(answer, "\n"));

	return 0;
}
