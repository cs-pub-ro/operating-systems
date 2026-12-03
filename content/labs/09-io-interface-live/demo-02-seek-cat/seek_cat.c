// SPDX-License-Identifier: BSD-3-Clause

/*
 * A cat that starts in the middle: the file is opened, its offset is moved
 * to the byte given on the command line with lseek(), and everything from
 * there to the end is printed.  What happened to the offset is reported on
 * standard error, so that standard output holds only the file's bytes.
 *
 *     ./seek_cat <file> <offset>
 *     ./seek_cat big.txt 1000
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

#define BUF_SIZE	4096

/* The write_all() of the previous demo. */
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

/*
 * Parse `arg` as a byte offset: a number in decimal, 0 or more, nothing but
 * digits, and small enough for an off_t.  Stores it in `*offset` and returns
 * 0, or returns -1 if `arg` is not such a number.
 */
static int parse_offset(const char *arg, off_t *offset)
{
	/*
	 * TODO 1: convert `arg` with strtoll(), and refuse what is not an
	 * offset: an empty string, a sign, anything after the digits, a
	 * number too large for a long long.  `man 3 strtoll` says how each
	 * of those shows up: in the end pointer, or in errno.
	 */

	*offset = 0;

	return 0;
}

int main(int argc, char *argv[])
{
	char buffer[BUF_SIZE];
	off_t offset, size = 0, end = 0;
	long long printed = 0;
	ssize_t n;
	int fd;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <file> <offset>\n", argv[0]);
		return 1;
	}

	if (parse_offset(argv[2], &offset) < 0) {
		fprintf(stderr, "%s: not a valid offset: '%s'\n", argv[0], argv[2]);
		return 1;
	}

	fd = open(argv[1], O_RDONLY);
	if (fd < 0) {
		perror(argv[1]);
		return 1;
	}

	/*
	 * TODO 2: find out where the end of the file is, with lseek(), which
	 * returns the offset it moved to: that is the size of the file, into
	 * `size`.  Check the result; on something that has no offset to
	 * move, such as a pipe, this is the call that fails.  On a failure,
	 * say why with perror() and leave through `fail`.
	 */

	/*
	 * An offset at or past the end is not an error for lseek(): there is
	 * simply nothing to read there.
	 */
	if (offset >= size)
		fprintf(stderr, "offset %lld is not before the end of the file (%lld bytes): nothing to print\n",
			(long long)offset, (long long)size);

	/*
	 * TODO 3: move the offset to `offset`, counted from the start of the
	 * file, and check the result.  Then print everything from there on:
	 * read() BUF_SIZE bytes at a time and write_all() them to standard
	 * output, as in the previous demo, adding up in `printed` how many
	 * bytes there were.  read() takes no offset: it reads from wherever
	 * the offset of the open file is.  Last, ask lseek() where the reads
	 * left the offset, without moving it, into `end`.
	 */

	fprintf(stderr, "printed %lld bytes; the offset went from %lld to %lld\n",
		printed, (long long)offset, (long long)end);

	close(fd);

	return 0;

fail:
	close(fd);

	return 1;
}
