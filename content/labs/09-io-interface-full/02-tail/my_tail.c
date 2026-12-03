// SPDX-License-Identifier: BSD-3-Clause

/*
 * A minimal tail: print the last lines of a file, 10 unless told otherwise.
 *
 *     ./my_tail [-n lines] [file]
 *
 * With no file, standard input is used.  A file that can be seeked is read
 * backwards from its end, one block at a time, until enough lines have been
 * found, so that the time it takes depends on the lines printed, not on the
 * size of the file.  An input that cannot be seeked, such as a pipe, is
 * read into memory whole, since there is no end to start from.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#define BLOCK_SIZE	4096
#define DEFAULT_LINES	10

/* Write all `count` bytes at `buf` to `fd`.  Returns 0, or -1. */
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
 * Read `count` bytes from `fd` into `buf`, calling read() as many times as
 * it takes.  Returns the number of bytes read, less than `count` only at the
 * end of the input, or -1 on error.
 */
static ssize_t read_full(int fd, void *buf, size_t count)
{
	char *p = buf;
	size_t total = 0;
	ssize_t n;

	while (total < count) {
		n = read(fd, p + total, count - total);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (n == 0)
			break;
		total += n;
	}

	return total;
}

/*
 * Find the offset at which the last `lines` lines of the file open at `fd`
 * start; `size` is the size of the file.  The file is read backwards, one
 * block of BLOCK_SIZE bytes at a time, from the last block to the first,
 * counting newlines from the end.  The newline that ends the last line is
 * not the start of a line, and is not counted.  Returns the offset, 0 if
 * the file has no more than `lines` lines, or -1 on error.
 */
static off_t find_start(int fd, off_t size, long lines)
{
	char block[BLOCK_SIZE];
	off_t pos = size;
	long found = 0;
	size_t len;
	ssize_t i;

	if (lines == 0)
		return size;

	while (pos > 0) {
		/* The block before `pos`; the first block may be shorter. */
		len = pos < BLOCK_SIZE ? (size_t)pos : BLOCK_SIZE;
		pos -= len;

		if (lseek(fd, pos, SEEK_SET) < 0)
			return -1;
		if (read_full(fd, block, len) != (ssize_t)len)
			return -1;

		for (i = len - 1; i >= 0; i--) {
			if (block[i] != '\n')
				continue;
			if (pos + i == size - 1)
				continue;	/* the end of the last line */
			found++;
			if (found == lines)
				return pos + i + 1;
		}
	}

	return 0;
}

/*
 * Print the last `lines` lines of the file open at `fd`, a file that can be
 * seeked and whose size is `size`.  Returns 0, or -1 on error.
 */
static int tail_seekable(int fd, off_t size, long lines)
{
	char buffer[BLOCK_SIZE];
	off_t start;
	ssize_t n;

	start = find_start(fd, size, lines);
	if (start < 0)
		return -1;

	/* From the start of the first line to print, to the end: demo 02. */
	if (lseek(fd, start, SEEK_SET) < 0)
		return -1;

	for (;;) {
		n = read(fd, buffer, sizeof(buffer));
		if (n == 0)
			return 0;
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (write_all(STDOUT_FILENO, buffer, n) < 0)
			return -1;
	}
}

/*
 * Print the last `lines` lines of an input that cannot be seeked, such as a
 * pipe.  There is no end to read backwards from, so the input is read to its
 * end first, into a buffer that doubles in size as it fills, and the lines
 * are looked for there.  Returns 0, or -1 on error.
 */
static int tail_stream(int fd, long lines)
{
	size_t size = 0, capacity = 64 * 1024, start = 0, i;
	char *data, *bigger;
	long found = 0;
	ssize_t n;
	int ret = -1;

	data = malloc(capacity);
	if (data == NULL)
		return -1;

	for (;;) {
		if (size == capacity) {
			bigger = realloc(data, 2 * capacity);
			if (bigger == NULL)
				goto out;
			data = bigger;
			capacity *= 2;
		}
		n = read(fd, data + size, capacity - size);
		if (n == 0)
			break;
		if (n < 0) {
			if (errno == EINTR)
				continue;
			goto out;
		}
		size += n;
	}

	/* The same backward count as find_start(), in memory. */
	start = lines == 0 ? size : 0;
	for (i = size; lines > 0 && i > 0; i--) {
		if (data[i - 1] != '\n' || i == size)
			continue;
		found++;
		if (found == lines) {
			start = i;
			break;
		}
	}

	ret = write_all(STDOUT_FILENO, data + start, size - start);

out:
	free(data);

	return ret;
}

int main(int argc, char *argv[])
{
	const char *name = "standard input";
	long lines = DEFAULT_LINES;
	char *end;
	off_t size;
	int fd = STDIN_FILENO;
	int opt, ret;

	while ((opt = getopt(argc, argv, "n:")) != -1) {
		switch (opt) {
		case 'n':
			errno = 0;
			lines = strtol(optarg, &end, 10);
			if (end == optarg || *end != '\0' || errno == ERANGE || lines < 0) {
				fprintf(stderr, "%s: not a number of lines: '%s'\n", argv[0], optarg);
				return 1;
			}
			break;
		default:
			fprintf(stderr, "Usage: %s [-n lines] [file]\n", argv[0]);
			return 1;
		}
	}
	if (argc - optind > 1) {
		fprintf(stderr, "Usage: %s [-n lines] [file]\n", argv[0]);
		return 1;
	}

	if (optind < argc) {
		name = argv[optind];
		fd = open(name, O_RDONLY);
		if (fd < 0) {
			perror(name);
			return 1;
		}
	}

	/*
	 * Whether the input can be seeked, and how large it is, is one call.
	 * A pipe or a terminal answers ESPIPE; some files under /proc, which
	 * are generated as they are read, have no end to seek to, and answer
	 * EINVAL.
	 */
	size = lseek(fd, 0, SEEK_END);
	if (size >= 0)
		ret = tail_seekable(fd, size, lines);
	else if (errno == ESPIPE || errno == EINVAL)
		ret = tail_stream(fd, lines);
	else
		ret = -1;

	if (ret < 0)
		perror(name);

	if (fd != STDIN_FILENO)
		close(fd);

	return ret < 0 ? 1 : 0;
}
