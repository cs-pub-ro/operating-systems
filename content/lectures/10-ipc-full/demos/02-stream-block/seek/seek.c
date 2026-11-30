// SPDX-License-Identifier: BSD-3-Clause

/*
 * Read four bytes from the standard input, go back to the start, and read
 * four bytes again.  Whether that works depends on what descriptor 0 leads
 * to: a block channel has positions, a stream channel does not.
 */

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "utils.h"

static const char *channel_type(const struct stat *st)
{
	if (S_ISREG(st->st_mode))
		return "a regular file";
	if (S_ISBLK(st->st_mode))
		return "a block device";
	if (S_ISCHR(st->st_mode))
		return "a character device";
	if (S_ISFIFO(st->st_mode))
		return "a pipe or a FIFO";
	if (S_ISSOCK(st->st_mode))
		return "a socket";
	return "something else";
}

static void read_four(void)
{
	char buffer[5];
	ssize_t n;

	n = read(0, buffer, 4);
	DIE(n < 0, "read");
	buffer[n] = '\0';
	/* What a terminal hands over ends in a newline; leave it out. */
	buffer[strcspn(buffer, "\n")] = '\0';
	printf("read(0, buffer, 4) = %zd: \"%s\"\n", n, buffer);
}

int main(void)
{
	struct stat st;
	off_t pos;
	int rc;

	rc = fstat(0, &st);
	DIE(rc < 0, "fstat");
	printf("descriptor 0 leads to %s, of size %lld\n", channel_type(&st),
	       (long long)st.st_size);

	read_four();

	/* Back to the first byte, to read it again. */
	pos = lseek(0, 0, SEEK_SET);
	if (pos < 0)
		printf("lseek(0, 0, SEEK_SET) refused: %s\n", strerror(errno));
	else
		printf("lseek(0, 0, SEEK_SET) = %lld\n", (long long)pos);

	read_four();

	return 0;
}
