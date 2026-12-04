// SPDX-License-Identifier: BSD-3-Clause

/*
 * A hex dump of a part of a file: `length` bytes, starting `offset` bytes
 * into the file, or `-offset` bytes before its end when the offset is
 * negative.  Without a length the dump goes on to the end of the file.
 *
 *     ./xxd_range <file> <offset> [length]
 *     ./xxd_range /usr/bin/ls 0 64
 *     ./xxd_range /usr/bin/ls -32
 *
 * For now the offset and the length are read and ignored: the program dumps
 * the whole file, to the standard output.
 */

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "hexline.h"

int main(int argc, char *argv[])
{
	unsigned char data[BYTES_PER_LINE];
	char line[LINE_LEN];
	long offset, length, pos;
	size_t n, len;
	FILE *in;

	if (argc != 3 && argc != 4) {
		fprintf(stderr, "Usage: %s <file> <offset> [length]\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	offset = atol(argv[2]);
	length = argc == 4 ? atol(argv[3]) : LONG_MAX;
	if (length < 0) {
		fprintf(stderr, "the length must not be negative\n");
		exit(EXIT_FAILURE);
	}

	in = fopen(argv[1], "rb");
	if (in == NULL) {
		perror(argv[1]);
		return -1;
	}

	/*
	 * TODO 1: move the file pointer to where the dump starts, with
	 * fseek(): `offset` bytes from the start of the file, or, when
	 * `offset` is negative, that many bytes back from its end.
	 */
	if (offset != 0)
		fprintf(stderr, "the offset %ld is not used yet\n", offset);

	/*
	 * TODO 2: `pos` is the offset printed in front of a line, counted
	 * from the start of the file. Use ftell() to find the offset when
	 * you move it from the end of the file (i.e. when you receive a
	 * negative number as an argument)
	 */
	pos = 0;

	/*
	 * The loop of the first demo.
	 *
	 * TODO 3: make it stop after `length` bytes.  The last line of the
	 * part may be a short one, in the middle of the file.
	 */
	while ((n = fread(data, 1, BYTES_PER_LINE, in)) > 0) {
		len = format_line(line, pos, data, n);
		if (fwrite(line, 1, len, stdout) != len) {
			perror("fwrite");
			fclose(in);
			return -1;
		}
		pos += n;
	}

	if (ferror(in)) {
		perror("fread");
		fclose(in);
		return -1;
	}

	fclose(in);

	return 0;
}
