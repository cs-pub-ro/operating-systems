// SPDX-License-Identifier: BSD-3-Clause

/*
 * Copy a file, replacing every occurrence of one character with another,
 * like tr, with system calls: open(), read(), write(), close().
 *
 *     ./tr <from> <to> <input> <output>
 *     ./tr a A input.txt output.txt
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define BLOCK_SIZE	4096

/* Replace every `from` in the `len` bytes at `buf` with `to`. */
static void translate(char *buf, size_t len, char from, char to)
{
	size_t i;

	for (i = 0; i < len; i++) {
		if (buf[i] == from)
			buf[i] = to;
	}
}

/*
 * Write all `len` bytes at `buf`, in as many calls as it takes: write()
 * may take fewer bytes than it was given, and says how many it took.
 */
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
	char from, to;
	int in, out;
	ssize_t n;

	if (argc != 5 || strlen(argv[1]) != 1 || strlen(argv[2]) != 1) {
		fprintf(stderr, "Usage: %s <from> <to> <input> <output>\n", argv[0]);
		fprintf(stderr, "<from> and <to> are one character each\n");
		exit(EXIT_FAILURE);
	}
	from = argv[1][0];
	to = argv[2][0];

	in = open(argv[3], O_RDONLY);
	if (in < 0) {
		perror(argv[3]);
		goto fail;
	}

	out = open(argv[4], O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (out < 0) {
		perror(argv[4]);
		goto fail_in;
	}

	/* A block in, changed where it lies, and out again. */
	while ((n = read(in, block, BLOCK_SIZE)) > 0) {
		translate(block, n, from, to);
		if (write_all(out, block, n) < 0) {
			perror("write");
			goto fail_out;
		}
	}
	if (n < 0) {
		perror("read");
		goto fail_out;
	}

	if (close(out) < 0) {
		perror("close");
		goto fail_in;
	}
	close(in);

	return 0;

fail_out:
	close(out);
fail_in:
	close(in);
fail:
	return -1;
}
