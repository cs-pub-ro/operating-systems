// SPDX-License-Identifier: BSD-3-Clause

/*
 * A hex dump of a file, written to another file, with system calls: open(),
 * read(), write(), close().
 *
 *     ./xxd_syscall <input> <output>
 */

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#include "hexline.h"

int main(int argc, char *argv[])
{
	if (argc != 3) {
		fprintf(stderr, "Usage: %s <input> <output>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	/*
	 * TODO 1: open the input file for reading and the output file for
	 * writing, with open().  Say with flags what "w" said to fopen(), and
	 * think about what a file that is created needs besides a name.
	 */

	/*
	 * TODO 2: the loop of xxd_stdio.c, with read() and write().  They
	 * return a number of bytes, and that number can be negative.
	 */

	/* TODO 3: was it the end of the file, or an error? */

	/* TODO 4: close both files. */

	return 0;
}
