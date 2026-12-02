/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef HEXLINE_H_
#define HEXLINE_H_

#include <stddef.h>

/* How many bytes of the file one line of the dump shows. */
#define BYTES_PER_LINE	16

/*
 * The longest line of the dump, its newline included: an offset, sixteen
 * bytes in hex, the same sixteen bytes as characters.
 *
 *     00000000: 4865 6c6c 6f2c 2077 6f72 6c64 210a 6162  Hello, world!.ab
 */
#define LINE_LEN	68

/*
 * Write into `line` the text of one line of the dump: the `len` bytes at
 * `data`, at most BYTES_PER_LINE of them, which are at `offset` in the file.
 * The line ends in a newline and has no terminating NUL; `line` needs room
 * for LINE_LEN characters.  Returns the number of characters written.
 */
size_t format_line(char *line, size_t offset, const unsigned char *data,
		   size_t len);

/* The size of the whole dump of a file of `size` bytes. */
size_t dump_size(size_t size);

#endif /* HEXLINE_H_ */
