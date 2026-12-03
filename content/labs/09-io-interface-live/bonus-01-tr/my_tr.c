// SPDX-License-Identifier: BSD-3-Clause

/*
 * A minimal tr: copy standard input to standard output, replacing every
 * character of SET1 with the character at the same position in SET2.
 *
 *     ./my_tr SET1 SET2
 *     ./my_tr a-z A-Z < file
 *
 * A set is a list of characters, in which `a-z` stands for every character
 * from `a` to `z`, and `\n`, `\t` and `\\` stand for a newline, a tab and a
 * backslash.  If SET2 is shorter than SET1, its last character is repeated
 * as many times as it takes; if it is longer, the rest of it is not used.
 * A character that appears twice in SET1 is translated as its last
 * appearance says.  Bytes are bytes: there is no notion of locale.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define BUF_SIZE	65536
#define SET_MAX		1024	/* the longest a set may be, once expanded */

/* Write all `count` bytes at `buf` to `fd`.  Returns 0, or -1. */
static int write_all(int fd, const void *buf, size_t count)
{
	const char *p = buf;
	ssize_t n;

	while (count > 0) {
		n = write(fd, p, count);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		p += n;
		count -= n;
	}

	return 0;
}

/*
 * The character at `*p`, which is one character of a set, or an escape of
 * two; `*p` is moved past it.  A backslash before any other character, or at
 * the end of the set, stands for itself.
 */
static unsigned char next_char(const unsigned char **p)
{
	unsigned char c = **p;

	(*p)++;
	if (c != '\\' || **p == '\0')
		return c;

	c = **p;
	(*p)++;
	switch (c) {
	case 'n':
		return '\n';
	case 't':
		return '\t';
	case '\\':
		return '\\';
	default:
		(*p)--;		/* not an escape: the backslash is itself */
		return '\\';
	}
}

/*
 * Expand the set `arg` into the characters it stands for, in order, into
 * `set`, which has room for SET_MAX characters.  A `-` with a character on
 * each side is a range; a `-` at the start or at the end of the set is
 * itself.  Returns the number of characters, or -1 if `arg` is not a valid
 * set: a range that goes backwards, or a set longer than SET_MAX.
 */
static int expand_set(const char *arg, unsigned char *set)
{
	/*
	 * TODO 1: walk `arg`, taking one character at a time with
	 * next_char(), which also turns the escapes into the characters they
	 * stand for.  A character followed by a '-' and another character is
	 * a range: put every character from the first to the second into
	 * `set`, and refuse a range that goes backwards.  Any other character
	 * goes into `set` as it is.  Refuse a set that grows past SET_MAX.
	 */

	(void)arg;
	(void)set;

	return 0;
}

int main(int argc, char *argv[])
{
	unsigned char set1[SET_MAX], set2[SET_MAX], table[256];
	unsigned char buffer[BUF_SIZE];
	int n1, n2, i;
	ssize_t n, j;

	if (argc != 3) {
		fprintf(stderr, "Usage: %s SET1 SET2\n", argv[0]);
		return 1;
	}

	n1 = expand_set(argv[1], set1);
	n2 = expand_set(argv[2], set2);
	if (n1 < 0 || n2 < 0)
		return 1;
	if (n2 == 0 && n1 > 0) {
		fprintf(stderr, "%s: SET2 must not be empty\n", argv[0]);
		return 1;
	}

	/*
	 * TODO 2: build `table`, one entry per byte value, saying what that
	 * byte becomes: every byte itself, except those in `set1`, each of
	 * which becomes the character at the same position in `set2`, or the
	 * last character of `set2` if `set2` is shorter.
	 */

	/*
	 * TODO 3: copy standard input to standard output through `buffer`,
	 * read() and write_all(), replacing every byte with its entry in
	 * `table` on the way.
	 */

	return 0;
}
