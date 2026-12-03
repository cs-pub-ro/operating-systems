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
	long long value;
	char *end;

	/* strtoll() would also take a sign and leading blanks. */
	if (!isdigit((unsigned char)arg[0]))
		return -1;

	errno = 0;
	value = strtoll(arg, &end, 10);
	if (end == arg || *end != '\0')
		return -1;		/* no digits, or something after them */
	if (errno == ERANGE)
		return -1;		/* too large for a long long */

	*offset = value;

	return 0;
}

int main(int argc, char *argv[])
{
	char buffer[BUF_SIZE];
	off_t offset, size, end;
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
	 * Where the end of the file is, which is its size.  On something that
	 * has no offset to move, such as a pipe, this is where it fails.
	 */
	size = lseek(fd, 0, SEEK_END);
	if (size < 0) {
		perror(argv[1]);
		goto fail;
	}

	/*
	 * An offset at or past the end is not an error for lseek(): there is
	 * simply nothing to read there.
	 */
	if (offset >= size)
		fprintf(stderr, "offset %lld is not before the end of the file (%lld bytes): nothing to print\n",
			(long long)offset, (long long)size);

	if (lseek(fd, offset, SEEK_SET) < 0) {
		perror("lseek");
		goto fail;
	}

	/*
	 * read() takes no offset: it reads from wherever the offset of the
	 * open file is, and moves it forward by what it read.
	 */
	for (;;) {
		n = read(fd, buffer, sizeof(buffer));
		if (n == 0)
			break;
		if (n < 0) {
			if (errno == EINTR)
				continue;
			perror("read");
			goto fail;
		}
		if (write_all(STDOUT_FILENO, buffer, n) < 0) {
			perror("write");
			goto fail;
		}
		printed += n;
	}

	/* Where the reads left the offset, without the program moving it. */
	end = lseek(fd, 0, SEEK_CUR);
	fprintf(stderr, "printed %lld bytes; the offset went from %lld to %lld\n",
		printed, (long long)offset, (long long)end);

	close(fd);

	return 0;

fail:
	close(fd);

	return 1;
}
