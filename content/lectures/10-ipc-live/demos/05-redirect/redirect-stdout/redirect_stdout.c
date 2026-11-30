// SPDX-License-Identifier: BSD-3-Clause

/*
 * Make the standard output of this process lead to a file.  The program
 * prints with puts(), as it always did; what changes is where entry 1 of the
 * file descriptor table points.
 *
 * The steps are reported on the standard error, which is left alone.
 */

#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

#include "utils.h"

static const char path[] = "out.txt";

int main(void)
{
	int fd;
	int rc;

	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	DIE(fd < 0, "open");
	fprintf(stderr, "open(\"%s\", O_WRONLY | O_CREAT | O_TRUNC) = %d\n",
		path, fd);

	/* Entry 1 now points to the channel entry fd points to. */
	rc = dup2(fd, 1);
	DIE(rc < 0, "dup2");
	fprintf(stderr, "dup2(%d, 1) = %d\n", fd, rc);

	/* Two entries lead to the file; one is enough. */
	rc = close(fd);
	DIE(rc < 0, "close");
	fprintf(stderr, "close(%d) = %d\n", fd, rc);

	puts("Hello, World!");
	fprintf(stderr, "puts(\"Hello, World!\") done\n");

	return 0;
}
