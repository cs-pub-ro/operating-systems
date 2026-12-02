// SPDX-License-Identifier: BSD-3-Clause

/*
 * Copy a file, with the functions of the C library: fopen(), fread(),
 * fwrite(), fclose().
 *
 *     ./copy <source> <destination>
 */

#include <stdio.h>
#include <stdlib.h>

#define BUFFER_SIZE	4096

int main(int argc, char *argv[])
{
	unsigned char buffer[BUFFER_SIZE];
	unsigned long long total = 0;
	FILE *src, *dst;
	size_t n;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <source> <destination>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	src = fopen(argv[1], "rb");
	if (src == NULL) {
		perror(argv[1]);
		goto fail;
	}

	/* "w": the destination is created, or emptied if it exists. */
	dst = fopen(argv[2], "wb");
	if (dst == NULL) {
		perror(argv[2]);
		goto fail_src;
	}

	/*
	 * fread() returns how many items it read, and the items are 1 byte
	 * each, so `n` is a number of bytes.  The last block of a file is
	 * usually shorter than the buffer: write `n` bytes, not BUFFER_SIZE.
	 */
	while ((n = fread(buffer, 1, BUFFER_SIZE, src)) > 0) {
		if (fwrite(buffer, 1, n, dst) != n) {
			perror("fwrite");
			goto fail_dst;
		}
		total += n;
	}

	/* The loop ends at the end of the file, and on an error: which one? */
	if (ferror(src)) {
		perror("fread");
		goto fail_dst;
	}

	/*
	 * The end of the copy may still be in the buffer of `dst`.  fclose()
	 * writes it out, and that write can fail like any other.
	 */
	if (fclose(dst) == EOF) {
		perror("fclose");
		goto fail_src;
	}
	fclose(src);

	printf("copied %llu bytes\n", total);

	return 0;

fail_dst:
	fclose(dst);
fail_src:
	fclose(src);
fail:
	return -1;
}
