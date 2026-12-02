// SPDX-License-Identifier: BSD-3-Clause

/*
 * A hex dump of a part of a file: `length` bytes, starting `offset` bytes
 * into the file, or `-offset` bytes before its end when the offset is
 * negative.  Without a length the dump goes on to the end of the file.
 *
 *     ./xxd_range <file> <offset> [length]
 *     ./xxd_range /usr/bin/ls 0 64
 *     ./xxd_range /usr/bin/ls -32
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
	size_t want, n, len;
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
		goto fail;
	}

	/*
	 * Move the file pointer, without reading what is skipped: from the
	 * start of the file, or backwards from its end.
	 */
	if (fseek(in, offset, offset < 0 ? SEEK_END : SEEK_SET) < 0) {
		perror("fseek");
		goto fail_in;
	}

	/* Where that is, counted from the start: the offset to print. */
	pos = ftell(in);
	if (pos < 0) {
		perror("ftell");
		goto fail_in;
	}

	/* The loop of the first demo, with a limit on how much it reads. */
	while (length > 0) {
		want = length < BYTES_PER_LINE ? length : BYTES_PER_LINE;
		n = fread(data, 1, want, in);
		if (n == 0)
			break;

		len = format_line(line, pos, data, n);
		if (fwrite(line, 1, len, stdout) != len) {
			perror("fwrite");
			goto fail_in;
		}
		pos += n;
		length -= n;
	}

	if (ferror(in)) {
		perror("fread");
		goto fail_in;
	}

	fclose(in);

	return 0;

fail_in:
	fclose(in);
fail:
	return -1;
}
