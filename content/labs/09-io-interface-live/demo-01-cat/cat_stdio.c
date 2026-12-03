// SPDX-License-Identifier: BSD-3-Clause

/*
 * A minimal cat, through the buffered streams of the C library: fopen(),
 * fread(), fwrite(), fclose().  The files named on the command line are
 * printed one after another on standard output.
 *
 *     ./cat_stdio <file>...
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>

/*
 * How many bytes the program asks for at a time.  It is small on purpose.
 * Rebuild with another size with `make -B BUF_SIZE=65536`.
 */
#ifndef BUF_SIZE
#define BUF_SIZE	64
#endif

/* Copy the file at `path` to standard output.  Returns 0, or -1 on error. */
static int cat_file(const char *path)
{
	unsigned char buffer[BUF_SIZE];
	size_t n;
	FILE *f;
	int ret = 0;

	/*
	 * TODO 1: open the file at `path` for reading, as a stream.  If it
	 * cannot be opened, say why with perror() and return -1.
	 */

	/*
	 * TODO 2: copy the stream to stdout, BUF_SIZE bytes at a time, with
	 * fread() and fwrite().  fread() returns fewer bytes than it was asked
	 * for at the end of the file, and on an error; after the loop,
	 * ferror() says which of the two it was.  An fwrite() that writes
	 * fewer bytes than it was given has failed.  Set `ret` to -1 for
	 * either error.
	 */

	/* TODO 3: close the stream. */

	return ret;
}

int main(int argc, char *argv[])
{
	int failed = 0;
	int i;

	if (argc < 2) {
		fprintf(stderr, "Usage: %s <file>...\n", argv[0]);
		return 1;
	}

	for (i = 1; i < argc; i++)
		if (cat_file(argv[i]) < 0)
			failed = 1;

	/*
	 * Whatever is still in the buffer of stdout reaches the kernel here,
	 * and an error in writing it, such as a full disk, shows only now.
	 */
	if (fflush(stdout) == EOF) {
		perror("stdout");
		failed = 1;
	}

	return failed;
}
