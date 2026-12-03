// SPDX-License-Identifier: BSD-3-Clause

/*
 * A minimal xxd: a hex dump, 16 bytes to a line, in the format `xxd` uses
 * when it is given no options:
 *
 *     00000000: 4865 6c6c 6f2c 2077 6f72 6c64 210a       Hello, world!.
 *
 * the offset of the line's first byte, in hex; the bytes in hex, two to a
 * group; and the bytes again as characters, with a '.' for every byte that
 * is not a printable ASCII character.
 *
 *     ./my_xxd [file]
 *
 * With no file, standard input is dumped.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

#define BYTES_PER_LINE	16

/*
 * Read `count` bytes from `fd` into `buf`, calling read() as many times as
 * it takes.  read() returns what is there: from a pipe or a terminal that
 * can be less than was asked for, long before the end of the input.
 * Returns the number of bytes read, which is less than `count` only at the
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
			break;		/* the end of the input */
		total += n;
	}

	return total;
}

/*
 * Print one line of the dump: the `n` bytes at `buf`, which start at
 * `offset` in the input.  `n` is BYTES_PER_LINE, except on the last line.
 */
static void print_line(unsigned long long offset, const unsigned char *buf, size_t n)
{
	size_t i;

	/* The offset: at least 8 hex digits. */
	printf("%08llx:", offset);

	/*
	 * The bytes in hex, a space before every group of two.  A byte that
	 * the last line does not have takes its two columns anyway, so that
	 * the characters start in the same column on every line.
	 */
	for (i = 0; i < BYTES_PER_LINE; i++) {
		if (i % 2 == 0)
			putchar(' ');
		if (i < n)
			printf("%02x", buf[i]);
		else
			printf("  ");
	}

	/* The characters: printable ASCII is 0x20 (space) to 0x7e ('~'). */
	printf("  ");
	for (i = 0; i < n; i++)
		putchar(buf[i] >= 0x20 && buf[i] <= 0x7e ? buf[i] : '.');
	putchar('\n');
}

int main(int argc, char *argv[])
{
	unsigned char buf[BYTES_PER_LINE];
	unsigned long long offset = 0;
	ssize_t n;
	int fd = STDIN_FILENO;
	int ret = 0;

	if (argc > 2) {
		fprintf(stderr, "Usage: %s [file]\n", argv[0]);
		return 1;
	}

	if (argc == 2) {
		fd = open(argv[1], O_RDONLY);
		if (fd < 0) {
			perror(argv[1]);
			return 1;
		}
	}

	while ((n = read_full(fd, buf, sizeof(buf))) > 0) {
		print_line(offset, buf, n);
		offset += n;
	}
	if (n < 0) {
		perror(argc == 2 ? argv[1] : "stdin");
		ret = 1;
	}

	if (fd != STDIN_FILENO)
		close(fd);

	/* The lines went to stdout's buffer; an error writing them shows here. */
	if (fflush(stdout) == EOF) {
		perror("stdout");
		ret = 1;
	}

	return ret;
}
