// SPDX-License-Identifier: BSD-3-Clause

/*
 * Print the arguments in capital letters by writing them to `tr`, with
 * run_command() in "w" mode.
 *
 *     ./shout <word>...
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "run_command.h"

int main(int argc, char *argv[])
{
	char *const command[] = { "tr", "a-z", "A-Z", NULL };
	pid_t pid;
	int fd;
	int i;

	if (argc < 2) {
		fprintf(stderr, "Usage: %s <word>...\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	fd = run_command(command, "w", &pid);
	if (fd < 0) {
		perror("run_command");
		return -1;
	}

	for (i = 1; i < argc; i++) {
		if (write(fd, argv[i], strlen(argv[i])) < 0 ||
		    write(fd, i < argc - 1 ? " " : "\n", 1) < 0) {
			perror("write");
			break;
		}
	}

	/* tr prints when its input ends, which is at the close in here. */
	return wait_command(fd, pid);
}
