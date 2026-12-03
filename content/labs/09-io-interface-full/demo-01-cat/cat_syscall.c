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
 * How many bytes one read() asks for.  Here there is no other buffer: every
 * read() and every write() is a system call.  Rebuild with another size
 * with `make -B BUF_SIZE=65536`.
 */
#ifndef BUF_SIZE
#define BUF_SIZE	64
#endif

/*
 * Write all `count` bytes at `buf` to `fd`.  A write() may write fewer bytes
 * than it was given, for instance when a signal arrives in the middle, or
 * the disk fills up; the rest is written by calling it again.  A write()
 * interrupted by a signal before it wrote anything fails with EINTR, and
 * is simply repeated.  Returns 0, or -1 with errno set.
 */
static int write_all(int fd, const void *buf, size_t count)
{
	const char *p = buf;
	ssize_t n;

	while (count > 0) {
		n = write(fd, p, count);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		p += n;
		count -= n;
	}

	return 0;
}

/* Copy the file at `path` to standard output.  Returns 0, or -1 on error. */
static int cat_file(const char *path)
{
	char buffer[BUF_SIZE];
	ssize_t n;
	int fd, ret = 0;

	fd = open(path, O_RDONLY);
	if (fd < 0) {
		perror(path);
		return -1;
	}

	for (;;) {
		n = read(fd, buffer, sizeof(buffer));
		if (n == 0)
			break;		/* the end of the file */
		if (n < 0) {
			if (errno == EINTR)
				continue;
			perror(path);
			ret = -1;
			break;
		}
		/* read() may return fewer bytes than asked: write those. */
		if (write_all(STDOUT_FILENO, buffer, n) < 0) {
			perror("write");
			ret = -1;
			break;
		}
	}

	if (close(fd) < 0) {
		perror("close");
		ret = -1;
	}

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
