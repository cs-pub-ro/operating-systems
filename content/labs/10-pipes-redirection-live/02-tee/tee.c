// SPDX-License-Identifier: BSD-3-Clause

/*
 * Copy the standard input to the standard output and to a file, like tee.
 *
 *     command | ./tee <file>
 */

#include <stdio.h>
#include <stdlib.h>

#define BLOCK_SIZE	4096

/*
 * TODO 2: write a function that writes all the bytes it is given:
 *
 *     static int write_all(int fd, const char *buf, size_t len)
 *
 * write() can write fewer bytes than you ask for, and returns how many it
 * wrote. Call write() in a loop until all `len` bytes are written. Return 0,
 * or -1 if a write() fails.
 */

int main(int argc, char *argv[])
{
	if (argc != 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	/*
	 * TODO 1: open the file argv[1] for writing, with open(). Create it
	 * if it does not exist, and empty it if it does. Check the result.
	 */

	/*
	 * TODO 3: read from the standard input (STDIN_FILENO) into a buffer
	 * of BLOCK_SIZE bytes, until read() returns 0. Write the bytes of
	 * every read() twice, with write_all(): to the standard output
	 * (STDOUT_FILENO) and to the file. Check for errors.
	 */

	/* TODO 4: close the file. */

	fprintf(stderr, "%s: nothing is copied yet\n", argv[1]);

	return -1;
}
