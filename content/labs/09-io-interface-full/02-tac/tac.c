// SPDX-License-Identifier: BSD-3-Clause

/*
 * Print the lines of a file last to first, like tac: find out how large the
 * file is, read all of it, and walk it backwards.
 *
 *     ./tac <file>
 */

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
	long size, i, end;
	char *text;
	FILE *in;

	if (argc != 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	in = fopen(argv[1], "rb");
	if (in == NULL) {
		perror(argv[1]);
		goto fail;
	}

	/*
	 * The size of the file is where its end is: move the file pointer
	 * there and ask where it got to.  Nothing is read by either call.
	 */
	if (fseek(in, 0, SEEK_END) < 0) {
		perror("fseek");
		goto fail_in;
	}
	size = ftell(in);
	if (size < 0) {
		perror("ftell");
		goto fail_in;
	}

	/* An empty file has no lines, and malloc(0) may return NULL. */
	if (size == 0) {
		fclose(in);
		return 0;
	}

	/* Back to the start: reading goes on from the file pointer. */
	if (fseek(in, 0, SEEK_SET) < 0) {
		perror("fseek");
		goto fail_in;
	}

	text = malloc(size);
	if (text == NULL) {
		perror("malloc");
		goto fail_in;
	}

	/* All of it, in one call: anything less is an error. */
	if (fread(text, 1, size, in) != (size_t) size) {
		if (ferror(in))
			perror("fread");
		else
			fprintf(stderr, "%s: shorter than its size said\n", argv[1]);
		goto fail_text;
	}

	/*
	 * A line starts after every newline but the last one of the file,
	 * which ends the last line and starts nothing.  Going backwards, each
	 * line found runs to where the one printed before it started.
	 */
	end = size;
	for (i = size - 1; i > 0; i--) {
		if (text[i - 1] != '\n')
			continue;
		if (fwrite(text + i, 1, end - i, stdout) != (size_t) (end - i))
			goto fail_write;
		end = i;
	}

	/* The first line of the file starts after no newline at all. */
	if (fwrite(text, 1, end, stdout) != (size_t) end)
		goto fail_write;

	if (fflush(stdout) == EOF)
		goto fail_write;

	free(text);
	fclose(in);

	return 0;

fail_write:
	perror("fwrite");
fail_text:
	free(text);
fail_in:
	fclose(in);
fail:
	return -1;
}
