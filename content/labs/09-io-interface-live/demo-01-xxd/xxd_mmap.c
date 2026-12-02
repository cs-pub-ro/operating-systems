// SPDX-License-Identifier: BSD-3-Clause

/*
 * A hex dump of a file, written to another file, with both files mapped in
 * memory: open(), mmap(), memcpy(), munmap(), close().
 *
 *     ./xxd_mmap <input> <output>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "hexline.h"

int main(int argc, char *argv[])
{
	if (argc != 3) {
		fprintf(stderr, "Usage: %s <input> <output>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	/*
	 * TODO 1: open both files, with open().  The output will be mapped
	 * for writing: check in `man 2 mmap` what that asks of the way it is
	 * opened.
	 */

	/*
	 * TODO 2: find out the size of the input, with fstat().  dump_size()
	 * says how large the dump of a file of that size is.
	 */

	/*
	 * TODO 3: give the output file the size of the dump.  Writing to
	 * memory cannot make a file longer.
	 */

	/*
	 * TODO 4: map the input, to be read, and the output, to be written,
	 * so that what is written to the memory ends up in the file.  mmap()
	 * refuses a length of 0: decide what the program does with an empty
	 * input.
	 */

	/*
	 * TODO 5: the loop, over two arrays: no call reads and no call
	 * writes.  format_line() takes its bytes straight from the input
	 * mapping, and memcpy() puts the line in the output mapping.
	 */

	/* TODO 6: unmap both, and close both. */

	return 0;
}
