// SPDX-License-Identifier: BSD-3-Clause

/*
 * Copy a file, replacing every occurrence of one character with another,
 * like tr, with system calls: open(), read(), write(), close().
 *
 *     ./tr <from> <to> <input> <output>
 *     ./tr a A input.txt output.txt
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define BLOCK_SIZE	4096

/*
 * TODO 3: write write_all(): write all `len` bytes at `buf`, however many
 * calls to write() that takes.  Returns 0 on success, -1 on an error.
 *
 *     static int write_all(int fd, const char *buf, size_t len)
 */

int main(int argc, char *argv[])
{
	char from, to;

	if (argc != 5 || strlen(argv[1]) != 1 || strlen(argv[2]) != 1) {
		fprintf(stderr, "Usage: %s <from> <to> <input> <output>\n", argv[0]);
		fprintf(stderr, "<from> and <to> are one character each\n");
		exit(EXIT_FAILURE);
	}
	from = argv[1][0];
	to = argv[2][0];

	/* TODO 1: open the input for reading and the output for writing. */

	/*
	 * TODO 2: read the input a block at a time; in each block, replace
	 * every `from` with `to`; write the block to the output.
	 */
	printf("'%c' is to become '%c': nothing is replaced yet\n", from, to);

	/* TODO 4: close both files. */

	return 0;
}
