// SPDX-License-Identifier: BSD-3-Clause

/*
 * popen(), without the shell: the command is an array of arguments, and
 * goes to execvp() as it is.
 */

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "run_command.h"

int run_command(char *const argv[], const char *mode, pid_t *pid)
{
	int fds[2];
	int reading;
	int ours;
	int theirs;
	int target;

	if (strcmp(mode, "r") == 0)
		reading = 1;
	else if (strcmp(mode, "w") == 0)
		reading = 0;
	else
		return -1;

	if (pipe(fds) < 0)
		return -1;

	/*
	 * To read from the command, the caller keeps the read end, and the
	 * write end becomes the standard output of the command.  To write
	 * to it, the other way round.
	 */
	if (reading) {
		ours = fds[0];
		theirs = fds[1];
		target = STDOUT_FILENO;
	} else {
		ours = fds[1];
		theirs = fds[0];
		target = STDIN_FILENO;
	}

	*pid = fork();
	if (*pid < 0) {
		close(fds[0]);
		close(fds[1]);
		return -1;
	}

	if (*pid == 0) {
		close(ours);
		if (dup2(theirs, target) < 0)
			_exit(127);
		close(theirs);

		execvp(argv[0], argv);

		perror(argv[0]);
		_exit(127);
	}

	close(theirs);

	return ours;
}

int wait_command(int fd, pid_t pid)
{
	int status;

	/* First the close: a command that reads waits for it. */
	close(fd);

	if (waitpid(pid, &status, 0) < 0)
		return -1;

	if (WIFEXITED(status))
		return WEXITSTATUS(status);

	return 128 + WTERMSIG(status);
}
