// SPDX-License-Identifier: BSD-3-Clause

/*
 * Count the lines of a file by running `wc -l`, with run_command(): the
 * name of the file is an argument of the command, whatever is in it.
 *
 *     ./lines_run <file>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "run_command.h"

int main(int argc, char *argv[])
{
	char *const command[] = { "wc", "-l", "--", argv[1], NULL };
	char answer[64];
	ssize_t n;
	pid_t pid;
	int fd;
	int status;

	if (argc != 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	fd = run_command(command, "r", &pid);
	if (fd < 0) {
		perror("run_command");
		return -1;
	}

	/* `wc -l` prints one short line: the number, then the name. */
	n = read(fd, answer, sizeof(answer) - 1);
	if (n < 0) {
		perror("read");
		n = 0;
	}
	answer[n] = '\0';

	status = wait_command(fd, pid);
	if (status != 0) {
		fprintf(stderr, "wc failed, with exit status %d\n", status);
		return -1;
	}

	printf("%ld lines (wc printed: %s)\n", atol(answer),
	       strtok(answer, "\n"));

	return 0;
}
