// SPDX-License-Identifier: BSD-3-Clause

/*
 * Print the last lines of a file, like tail -n: start at the end of the
 * file and read backwards, a block at a time, until enough newlines have
 * been seen; then print from there to the end.  Most of the file is never
 * read.
 *
 *     ./tail <lines> <file>
 *     ./tail 5 tail.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#define BLOCK_SIZE	4096

/*
 * The offset in the file at which its last `lines` lines start: the whole
 * file if it has no more lines than that.  Returns -1 on an error.
 */
static off_t find_start(int fd, long lines)
{
	char block[BLOCK_SIZE];
	long newlines = 0;
	off_t size, pos;
	ssize_t len, i;

	/* Where the end is, which is also how large the file is. */
	size = lseek(fd, 0, SEEK_END);
	if (size < 0) {
		perror("lseek");
		return -1;
	}

	if (lines == 0)
		return size;

	/* `pos` is where the part of the file already looked at starts. */
	pos = size;
	while (pos > 0) {
		/* The block before it; the first block of a file may be short. */
		len = pos < BLOCK_SIZE ? pos : BLOCK_SIZE;
		pos -= len;

		if (lseek(fd, pos, SEEK_SET) < 0) {
			perror("lseek");
			return -1;
		}
		if (read(fd, block, len) != len) {
			perror("read");
			return -1;
		}

		for (i = len - 1; i >= 0; i--) {
			if (block[i] != '\n')
				continue;
			/* The last byte of the file ends a line; it starts none. */
			if (pos + i == size - 1)
				continue;
			newlines++;
			if (newlines == lines)
				return pos + i + 1;
		}
	}

	/* The start of the file was reached first: all of it is wanted. */
	return 0;
}

/* Write all `len` bytes at `buf`, in as many calls as it takes. */
static int write_all(int fd, const char *buf, size_t len)
{
	size_t done = 0;
	ssize_t n;

	while (done < len) {
		n = write(fd, buf + done, len - done);
		if (n < 0)
			return -1;
		done += n;
	}

	return 0;
}

int main(int argc, char *argv[])
{
	char block[BLOCK_SIZE];
	off_t start;
	long lines;
	ssize_t n;
	int fd;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <lines> <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	lines = atol(argv[1]);
	if (lines < 0) {
		fprintf(stderr, "the number of lines must not be negative\n");
		exit(EXIT_FAILURE);
	}

	fd = open(argv[2], O_RDONLY);
	if (fd < 0) {
		perror(argv[2]);
		goto fail;
	}

	start = find_start(fd, lines);
	if (start < 0)
		goto fail_fd;

	/* The search left the file pointer wherever its last read ended. */
	if (lseek(fd, start, SEEK_SET) < 0) {
		perror("lseek");
		goto fail_fd;
	}

	/* From there to the end of the file, to the standard output. */
	while ((n = read(fd, block, BLOCK_SIZE)) > 0) {
		if (write_all(STDOUT_FILENO, block, n) < 0) {
			perror("write");
			goto fail_fd;
		}
	}
	if (n < 0) {
		perror("read");
		goto fail_fd;
	}

	close(fd);

	return 0;

fail_fd:
	close(fd);
fail:
	return -1;
}
