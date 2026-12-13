// SPDX-License-Identifier: BSD-3-Clause

/*
 * Copy the standard input to the standard output and to a file, like tee.
 *
 *     command | ./tee <file>
 */

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define BLOCK_SIZE	4096

/*
 * Write all the `len` bytes: write() may take fewer than it was given,
 * above all when the descriptor is a pipe.
 *
 * Returns 0, or -1 if a write failed.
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
	ssize_t n;
	int fd;
	int rc = 0;

	if (argc != 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0) {
		perror(argv[1]);
		return -1;
	}

	/*
	 * read() returns what there is, as soon as there is something: a
	 * line typed at a terminal, or whatever the command at the other end
	 * of a pipe has written so far.  That is what makes the output
	 * appear while the command runs.
	 */
	while ((n = read(STDIN_FILENO, block, sizeof(block))) > 0) {
		if (write_all(STDOUT_FILENO, block, n) < 0) {
			perror("standard output");
			rc = -1;
			break;
		}
		if (write_all(fd, block, n) < 0) {
			perror(argv[1]);
			rc = -1;
			break;
		}
	}

	if (n < 0) {
		perror("standard input");
		rc = -1;
	}

	if (close(fd) < 0) {
		perror(argv[1]);
		rc = -1;
	}

	return rc;
}
