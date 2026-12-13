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
	int fds[2] = { STDIN_FILENO, -1 };
	pid_t pid = -1;
	FILE *in;
	int count;
	int status = 0;

	if (argc > 1)
		command = argv + 1;

	/*
	 * Until you do the TODOs, there is no pipe and no child: fds[0] is
	 * the standard input, and the program works as `df -P | ./df_pipe`.
	 */
	fprintf(stderr, "not running '%s' yet: reading the standard input\n",
		command[0]);

	/*
	 * TODO 1: create a pipe in `fds` with pipe(), then create a child
	 * with fork() and keep the result in `pid`. Check both calls.
	 * fds[0] is the end you read from, fds[1] the end you write to.
	 */

	/*
	 * TODO 2: in the child (pid == 0):
	 *   - close the read end: the child does not read from the pipe;
	 *   - make the write end the standard output, with dup2();
	 *   - close fds[1]: descriptor 1 is the write end now;
	 *   - run the command: execvp(command[0], command);
	 *   - if execvp() returns, it failed: print a message with perror()
	 *     and end the child with _exit(127).
	 */

	/*
	 * TODO 3: in the parent, close the write end. The parent does not
	 * write to the pipe.
	 */

	/* From here on, as in the first demo. */
	in = fdopen(fds[0], "r");
	if (in == NULL) {
		perror("fdopen");
		close(fds[0]);
		return -1;
	}

	count = read_usage(in, &fullest);
	fclose(in);

	/* Wait for the child, if there is one. */
	if (pid > 0 && waitpid(pid, &status, 0) < 0) {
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
