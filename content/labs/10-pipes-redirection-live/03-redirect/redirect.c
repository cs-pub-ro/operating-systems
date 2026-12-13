// SPDX-License-Identifier: BSD-3-Clause

/*
 * Run a command with its standard output and its standard error in one
 * file: what the shell does for `command &> file`.
 *
 *     ./redirect <file> <command> [arguments]...
 *
 * The exit status is the one of the command.
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
	pid_t pid;
	int status;

	if (argc < 3) {
		fprintf(stderr, "Usage: %s <file> <command> [arguments]...\n",
			argv[0]);
		exit(EXIT_FAILURE);
	}

	pid = fork();
	if (pid < 0) {
		perror("fork");
		return -1;
	}

	if (pid == 0) {
		/*
		 * This is the child. You do the redirection here, so that it
		 * applies to the command and not to the parent.
		 */

		/*
		 * TODO 1: open the file argv[1] for writing, with open().
		 * Create it if it does not exist, and empty it if it does.
		 * If open() fails, print a message and call _exit(127).
		 */

		/*
		 * TODO 2: make the file the standard output and the standard
		 * error, with two calls to dup2(). Then close the descriptor
		 * that open() returned: the command does not need it.
		 */

		/*
		 * TODO 3: run the command with execvp(). The name of the
		 * command is argv[2], and its argument array starts at
		 * argv + 2. If execvp() returns, it failed: print a message
		 * with perror() and call _exit(127).
		 */

		fprintf(stderr, "%s: not run yet\n", argv[2]);
		_exit(127);
	}

	if (waitpid(pid, &status, 0) < 0) {
		perror("waitpid");
		return -1;
	}

	/*
	 * TODO 4: return the exit status of the command. If the command
	 * exited (WIFEXITED), its status is WEXITSTATUS(status). If a signal
	 * ended it, return 128 + WTERMSIG(status), as the shell does.
	 */

	return 0;
}
