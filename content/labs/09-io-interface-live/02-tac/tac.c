// SPDX-License-Identifier: BSD-3-Clause

/*
 * Print the lines of a file last to first, like tac: find out how large the
 * file is, read all of it, and walk it backwards.
 *
 *     ./tac <file>
 */

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
	if (argc != 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	/* TODO 1: open the file, with fopen(). */

	/*
	 * TODO 2: find out the size of the file, with fseek() and ftell(),
	 * and leave the file pointer where reading has to start.
	 */

	/*
	 * TODO 3: get a buffer of that size and read the whole file into it.
	 * Decide what an empty file means for the two calls.
	 */

	/*
	 * TODO 4: walk the buffer backwards and write every line to the
	 * standard output, with fwrite(): the last line first.  A line is not
	 * a string: nothing ends it with a NUL.
	 */

	/* TODO 5: release what the program holds: the buffer, the file. */

	return 0;
}
