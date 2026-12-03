// SPDX-License-Identifier: BSD-3-Clause

/*
 * A minimal cat, through system calls only: open(), read(), write(),
 * close().  The files named on the command line are printed one after
 * another on standard output.
 *
 *     ./cat_syscall <file>...
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

/*
 * How many bytes one read() asks for.  Rebuild with another size with
 * `make -B BUF_SIZE=65536`.
 */
#ifndef BUF_SIZE
#define BUF_SIZE	64
#endif

/*
 * Write all `count` bytes at `buf` to `fd`.  Returns 0, or -1 with errno
 * set.
 */
static int write_all(int fd, const void *buf, size_t count)
{
	/*
	 * TODO 1: write() returns how many bytes it wrote, and that may be
	 * fewer than it was given: call it again, for the rest, until there
	 * is no rest.  A write() that a signal interrupted before it wrote
	 * anything fails with errno set to EINTR, and is simply repeated;
	 * any other failure is returned.
	 */

	return 0;
}

/* Copy the file at `path` to standard output.  Returns 0, or -1 on error. */
static int cat_file(const char *path)
{
	char buffer[BUF_SIZE];
	ssize_t n;
	int fd, ret = 0;

	/*
	 * TODO 2: open the file at `path` for reading only.  open() returns
	 * a file descriptor, or -1; on -1, say why with perror() and
	 * return -1.
	 */

	/*
	 * TODO 3: read() BUF_SIZE bytes at a time, and write_all() each part
	 * to STDOUT_FILENO.  read() returns 0 at the end of the file, -1 on
	 * an error (repeat it on EINTR), and otherwise the number of bytes
	 * it read, which can be fewer than asked for: write exactly those.
	 * Set `ret` to -1 on an error, and stop.
	 */

	/* TODO 4: close the file descriptor. */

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

	return failed;
}
