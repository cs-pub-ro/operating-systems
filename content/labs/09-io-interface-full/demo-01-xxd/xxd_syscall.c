// SPDX-License-Identifier: BSD-3-Clause

/*
 * A hex dump of a file, written to another file, with system calls: open(),
 * read(), write(), close().
 *
 *     ./xxd_syscall <input> <output>
 */

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#include "hexline.h"

int main(int argc, char *argv[])
{
	unsigned char data[BYTES_PER_LINE];
	char line[LINE_LEN];
	size_t offset = 0;
	ssize_t n;
	size_t len;
	int in, out;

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
	 * What "w" stands for in fopen(): write only, create the file if it
	 * is not there, empty it if it is.  A file that is created needs
	 * permissions, and they are the third argument.
	 */
	out = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (out < 0) {
		perror(argv[2]);
		goto fail_in;
	}

	/* Sixteen bytes in, one line out: two system calls for every line. */
	while ((n = read(in, data, BYTES_PER_LINE)) > 0) {
		len = format_line(line, offset, data, n);
		if (write(out, line, len) != (ssize_t) len) {
			perror("write");
			goto fail_out;
		}
		offset += n;
	}

	/* read() returns 0 at the end of the file, and -1 on an error. */
	if (n < 0) {
		perror("read");
		goto fail_out;
	}

	/* Nothing is kept in this process: there is nothing to flush. */
	close(out);
	close(in);

	return 0;

fail_out:
	close(out);
fail_in:
	close(in);
fail:
	return -1;
}
