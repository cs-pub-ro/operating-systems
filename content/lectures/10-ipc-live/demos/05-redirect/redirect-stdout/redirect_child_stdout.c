// SPDX-License-Identifier: BSD-3-Clause

/*
 * What a shell does for "ls > out.txt": open the file, make a child, point
 * the child's entry 1 at the file, and only then run ls in it.  ls writes to
 * its standard output, and never learns that it is a file.
 */

#include <fcntl.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"

static const char path[] = "out.txt";

int main(void)
{
	int status;
	pid_t pid;
	int fd;
	int rc;

	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	DIE(fd < 0, "open");
	printf("[parent %d] open(\"%s\") = %d\n", getpid(), path, fd);
	fflush(stdout);

	pid = fork();
	DIE(pid < 0, "fork");

	if (pid == 0) {
		/* Still our code, in the child: rearrange its table. */
		fprintf(stderr, "[child  %d] dup2(%d, 1), close(%d), exec ls\n",
			getpid(), fd, fd);
		rc = dup2(fd, 1);
		DIE(rc < 0, "dup2");
		close(fd);

		/* The table survives exec(): ls starts with entry 1 as set. */
		execl("/bin/ls", "ls", NULL);
		DIE(1, "execl");
	}

	/* The parent has no use for the file; its own entry 1 is untouched. */
	close(fd);

	rc = waitpid(pid, &status, 0);
	DIE(rc < 0, "waitpid");
	printf("[parent %d] the child ended; this line is on the terminal\n",
	       getpid());

	return 0;
}
