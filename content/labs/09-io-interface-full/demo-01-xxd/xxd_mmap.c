// SPDX-License-Identifier: BSD-3-Clause

/*
 * A hex dump of a file, written to another file, with both files mapped in
 * memory: open(), mmap(), memcpy(), munmap(), close().
 *
 *     ./xxd_mmap <input> <output>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "hexline.h"

int main(int argc, char *argv[])
{
	const unsigned char *src;
	char line[LINE_LEN];
	size_t in_size, out_size;
	size_t offset, pos, n, len;
	struct stat st;
	int in, out;
	char *dst;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <input> <output>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	in = open(argv[1], O_RDONLY);
	if (in < 0) {
		perror(argv[1]);
		goto fail;
	}

	/*
	 * Read and write: a shared mapping that is written needs a file that
	 * was opened for reading as well.
	 */
	out = open(argv[2], O_RDWR | O_CREAT | O_TRUNC, 0644);
	if (out < 0) {
		perror(argv[2]);
		goto fail_in;
	}

	/* A mapping has a length, so the size of the file comes first. */
	if (fstat(in, &st) < 0) {
		perror("fstat");
		goto fail_out;
	}
	in_size = st.st_size;
	out_size = dump_size(in_size);

	/* Nothing to map: the output is empty already, and mmap() of 0 fails. */
	if (in_size == 0)
		goto done;

	/*
	 * Writing to memory cannot make a file longer.  The output gets its
	 * size before its first byte.
	 */
	if (ftruncate(out, out_size) < 0) {
		perror("ftruncate");
		goto fail_out;
	}

	src = mmap(NULL, in_size, PROT_READ, MAP_PRIVATE, in, 0);
	if (src == MAP_FAILED) {
		perror("mmap");
		goto fail_out;
	}

	/* Shared: what is written to this memory is written to the file. */
	dst = mmap(NULL, out_size, PROT_READ | PROT_WRITE, MAP_SHARED, out, 0);
	if (dst == MAP_FAILED) {
		perror("mmap");
		goto fail_src;
	}

	/* The files are two arrays now, and the loop has no I/O call in it. */
	pos = 0;
	for (offset = 0; offset < in_size; offset += n) {
		n = in_size - offset;
		if (n > BYTES_PER_LINE)
			n = BYTES_PER_LINE;

		len = format_line(line, offset, src + offset, n);
		memcpy(dst + pos, line, len);
		pos += len;
	}

	munmap(dst, out_size);
	munmap((void *) src, in_size);

done:
	close(out);
	close(in);

	return 0;

fail_src:
	munmap((void *) src, in_size);
fail_out:
	close(out);
fail_in:
	close(in);
fail:
	return -1;
}
