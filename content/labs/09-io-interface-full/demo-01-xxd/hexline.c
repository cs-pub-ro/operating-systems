// SPDX-License-Identifier: BSD-3-Clause

/*
 * The text of a hex dump, in the format of xxd.  Nothing in this file does
 * any input or output: it turns bytes into characters, in memory.
 */

#include <ctype.h>

#include "hexline.h"

/* What comes before the bytes: eight hex digits, a colon and a space. */
#define OFFSET_LEN	10

static const char hex_digits[] = "0123456789abcdef";

size_t format_line(char *line, size_t offset, const unsigned char *data,
		   size_t len)
{
	char *p = line;
	size_t i;
	int shift;

	/* The offset of the first byte of the line. */
	for (shift = 28; shift >= 0; shift -= 4)
		*p++ = hex_digits[(offset >> shift) & 0xf];
	*p++ = ':';
	*p++ = ' ';

	/*
	 * The bytes in hex, two by two.  A last line that is not full is
	 * padded with spaces, so that the characters stay in their column.
	 */
	for (i = 0; i < BYTES_PER_LINE; i++) {
		if (i < len) {
			*p++ = hex_digits[data[i] >> 4];
			*p++ = hex_digits[data[i] & 0xf];
		} else {
			*p++ = ' ';
			*p++ = ' ';
		}
		if (i % 2 == 1)
			*p++ = ' ';
	}
	*p++ = ' ';

	/* The same bytes as characters, with a dot for what does not print. */
	for (i = 0; i < len; i++)
		*p++ = isprint(data[i]) ? data[i] : '.';
	*p++ = '\n';

	return p - line;
}

size_t dump_size(size_t size)
{
	size_t full = size / BYTES_PER_LINE;
	size_t rest = size % BYTES_PER_LINE;
	size_t total = full * LINE_LEN;

	/* A last line that is not full is shorter by the missing characters. */
	if (rest != 0)
		total += LINE_LEN - BYTES_PER_LINE + rest;

	return total;
}
