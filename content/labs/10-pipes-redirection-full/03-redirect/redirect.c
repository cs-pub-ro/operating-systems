// SPDX-License-Identifier: BSD-3-Clause

/*
 * Run a command with its standard output and its standard error in one
 * file: what the shell does for `command &> file`.
 *
 *     ./redirect <file> <command> [arguments]...
 *
 * The exit status is the one of the command.
 */

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
	pid_t pid;
	int status;
	int fd;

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
		 * The child: the redirection is done here, so that it is the
		 * command's, and the parent keeps its own output.
		 */
		fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
		if (fd < 0) {
			perror(argv[1]);
			_exit(127);
		}

		/*
		 * One open file, three descriptors on it: fd, 1 and 2.  They
		 * share one file pointer, so what is written through 1 and
		 * what is written through 2 follow each other in the file.
		 */
		if (dup2(fd, STDOUT_FILENO) < 0 ||
		    dup2(fd, STDERR_FILENO) < 0) {
			perror("dup2");
			_exit(127);
		}
		close(fd);

		execvp(argv[2], argv + 2);

		/*
		 * Only reached if the command could not be started.  The
		 * message goes to the standard error, which is the file now.
		 */
		perror(argv[2]);
		_exit(127);
	}

	if (waitpid(pid, &status, 0) < 0) {
		perror("waitpid");
		return -1;
	}

	if (WIFEXITED(status))
		return WEXITSTATUS(status);

	/* Killed by a signal: the shell's convention is 128 + the signal. */
	return 128 + WTERMSIG(status);
}
