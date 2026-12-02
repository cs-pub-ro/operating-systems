// SPDX-License-Identifier: BSD-3-Clause

/*
 * Copy a file, with the functions of the C library: fopen(), fread(),
 * fwrite(), fclose().
 *
 *     ./copy <source> <destination>
 */

#include <stdio.h>
#include <stdlib.h>

#define BUFFER_SIZE	4096

int main(int argc, char *argv[])
{
	unsigned long long total = 0;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <source> <destination>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	/* TODO 1: open the source for reading. */

	/*
	 * TODO 2: open the destination for writing.  If this fails, the
	 * source is open, and should not stay so.
	 */

	/*
	 * TODO 3: copy, BUFFER_SIZE bytes at a time, and count in `total` the
	 * bytes that were copied.  A file is rarely a whole number of buffers.
	 */

	/* TODO 4: the loop has ended.  Why? */

	/* TODO 5: close both files, and check what can still go wrong. */

	printf("copied %llu bytes\n", total);

	return 0;
}
