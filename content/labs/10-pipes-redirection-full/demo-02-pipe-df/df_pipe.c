// SPDX-License-Identifier: BSD-3-Clause

/*
 * Find the fullest file system, by running `df -P` and reading what it
 * prints, without popen() and without a shell: pipe(), fork(), dup2(),
 * exec().
 *
 *     ./df_pipe [command [arguments]...]
 *
 * Without a command, it runs `df -P`.
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "usage.h"

int main(int argc, char *argv[])
{
	char *const df[] = { "df", "-P", NULL };
	char *const *command = df;
	struct usage fullest;
	int fds[2];
	pid_t pid;
	FILE *in;
	int count;
	int status;

	if (argc > 1)
		command = argv + 1;

	/* fds[0] is the end to read from, fds[1] the end to write to. */
	if (pipe(fds) < 0) {
		perror("pipe");
		return -1;
	}

	pid = fork();
	if (pid < 0) {
		perror("fork");
		close(fds[0]);
		close(fds[1]);
		return -1;
	}

	if (pid == 0) {
		/*
		 * The child.  It does not read from the pipe.  Its standard
		 * output becomes the write end; after dup2() the write end
		 * has two descriptors, and the command needs only one.
		 */
		close(fds[0]);
		if (dup2(fds[1], STDOUT_FILENO) < 0) {
			perror("dup2");
			_exit(127);
		}
		close(fds[1]);

		execvp(command[0], command);

		/* Only reached if the command could not be started. */
		perror(command[0]);
		_exit(127);
	}

	/*
	 * The parent.  It does not write to the pipe, and it has to say so:
	 * the end of the data is seen only when every write end is closed.
	 */
	close(fds[1]);

	/* From here on, as in the first demo. */
	in = fdopen(fds[0], "r");
	if (in == NULL) {
		perror("fdopen");
		close(fds[0]);
		return -1;
	}

	count = read_usage(in, &fullest);
	fclose(in);

	if (waitpid(pid, &status, 0) < 0) {
		perror("waitpid");
		return -1;
	}
	if (!WIFEXITED(status)) {
		fprintf(stderr, "the command did not end by itself\n");
		return -1;
	}
	if (WEXITSTATUS(status) != 0) {
		fprintf(stderr, "the command failed, with exit status %d\n",
			WEXITSTATUS(status));
		return -1;
	}

	if (count <= 0) {
		fprintf(stderr, "no file system in the output\n");
		return -1;
	}

	printf("%d file systems; the fullest is %s, on %s: %d%% used\n",
	       count, fullest.filesystem, fullest.mount, fullest.percent);

	return 0;
}
