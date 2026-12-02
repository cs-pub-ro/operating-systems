// SPDX-License-Identifier: BSD-3-Clause

/*
 * Print the last lines of a file, like tail -n: start at the end of the
 * file and read backwards, a block at a time, until enough newlines have
 * been seen; then print from there to the end.  Most of the file is never
 * read.
 *
 *     ./tail <lines> <file>
 *     ./tail 5 tail.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#define BLOCK_SIZE	4096

/*
 * TODO 2: write find_start(): the offset in the file at which its last
 * `lines` lines start, or -1 on an error.
 *
 *     static off_t find_start(int fd, long lines)
 *
 * Find the end of the file with lseek().  Then go backwards from there, one
 * block of BLOCK_SIZE bytes at a time: move the file pointer to the start of
 * the block, read the block, look through it for newlines, last byte first.
 */

int main(int argc, char *argv[])
{
	long lines;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <lines> <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	lines = atol(argv[1]);
	if (lines < 0) {
		fprintf(stderr, "the number of lines must not be negative\n");
		exit(EXIT_FAILURE);
	}

	/* TODO 1: open the file, with open(). */

	/* TODO 3: find where the last `lines` lines start. */

	/*
	 * TODO 4: write the file from there to its end to the standard
	 * output, with read() and write().  Think about where the search left
	 * the file pointer.
	 */

	/* TODO 5: close the file. */

	return 0;
}
