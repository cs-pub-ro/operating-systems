// SPDX-License-Identifier: BSD-3-Clause

/*
 * A hex dump of a file, written to another file, with the functions of the
 * C library: fopen(), fread(), fwrite(), fclose().
 *
 *     ./xxd_stdio <input> <output>
 */

#include <stdio.h>
#include <stdlib.h>

#include "hexline.h"

int main(int argc, char *argv[])
{
	unsigned char data[BYTES_PER_LINE];
	char line[LINE_LEN];
	size_t offset = 0;
	size_t n, len;
	FILE *in, *out;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <input> <output>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	/* "b": the bytes as they are.  It changes nothing on Linux. */
	in = fopen(argv[1], "rb");
	if (in == NULL) {
		perror(argv[1]);
		goto fail;
	}

	/* "w": create the file if it is not there, empty it if it is. */
	out = fopen(argv[2], "wb");
	if (out == NULL) {
		perror(argv[2]);
		goto fail_in;
	}

	/* Sixteen bytes in, one line out, until there is nothing left. */
	while ((n = fread(data, 1, BYTES_PER_LINE, in)) > 0) {
		len = format_line(line, offset, data, n);
		if (fwrite(line, 1, len, out) != len) {
			perror("fwrite");
			goto fail_out;
		}
		offset += n;
	}

	/* fread() returns 0 at the end of the file and on an error alike. */
	if (ferror(in)) {
		perror("fread");
		goto fail_out;
	}

	/*
	 * The last lines are still in the buffer of `out`, in this process;
	 * fclose() is what hands them to the kernel, and it can fail.
	 */
	if (fclose(out) == EOF) {
		perror("fclose");
		goto fail_in;
	}
	fclose(in);

	return 0;

fail_out:
	fclose(out);
fail_in:
	fclose(in);
fail:
	return -1;
}
