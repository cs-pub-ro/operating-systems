// SPDX-License-Identifier: BSD-3-Clause

/*
 * Ask for a new password twice, as passwd does, and say whether the two
 * are the same.  What is typed is not shown: the terminal is told not to
 * echo it, and is told to echo again afterwards.
 *
 *     ./password
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define PASSWORD_LEN	128

/*
 * Turn the echo of the terminal behind `fd` off, and keep in `*saved` the
 * settings it had.  Returns 1 if the echo was turned off, 0 if `fd` is not
 * a terminal, in which case there is nothing to turn off, and -1 on an
 * error.
 */
static int echo_off(int fd, struct termios *saved)
{
	struct termios quiet;

	/* The settings of the terminal, as they are now. */
	if (tcgetattr(fd, saved) < 0) {
		if (errno == ENOTTY)
			return 0;
		perror("tcgetattr");
		return -1;
	}

	/*
	 * A copy with one flag cleared.  ECHONL is left as it was, which is
	 * off, so the Enter that ends the password is not shown either.
	 */
	quiet = *saved;
	quiet.c_lflag &= ~ECHO;

	/* TCSAFLUSH: drop what was typed before the prompt was there. */
	if (tcsetattr(fd, TCSAFLUSH, &quiet) < 0) {
		perror("tcsetattr");
		return -1;
	}

	return 1;
}

/* Give the terminal behind `fd` the settings in `*saved` back. */
static void echo_restore(int fd, const struct termios *saved)
{
	if (tcsetattr(fd, TCSAFLUSH, saved) < 0)
		perror("tcsetattr");
}

/*
 * Print the prompt and read one line from the standard input into
 * `password`, without its newline and without showing it.
 * Returns 0 on success, -1 if there was nothing to read.
 */
static int read_password(const char *prompt, char *password, size_t size)
{
	struct termios saved;
	int quiet, rc = 0;

	/* No newline after the prompt, so nothing would send it by itself. */
	fputs(prompt, stdout);
	fflush(stdout);

	quiet = echo_off(STDIN_FILENO, &saved);
	if (quiet < 0)
		return -1;

	if (fgets(password, size, stdin) == NULL)
		rc = -1;
	else
		password[strcspn(password, "\n")] = '\0';

	/*
	 * On every way out, an error included: the settings are the
	 * terminal's, not the program's, and outlive it.
	 */
	if (quiet) {
		echo_restore(STDIN_FILENO, &saved);
		/* The Enter was not echoed: end the line of the prompt. */
		fputc('\n', stdout);
	}

	return rc;
}

int main(void)
{
	char first[PASSWORD_LEN], second[PASSWORD_LEN];

	if (read_password("New password: ", first, sizeof(first)) < 0 ||
	    read_password("Retype new password: ", second, sizeof(second)) < 0) {
		fprintf(stderr, "no password was given\n");
		return -1;
	}

	if (strcmp(first, second) != 0) {
		printf("Sorry, the passwords do not match.\n");
		return 1;
	}

	printf("The passwords match: %zu characters.\n", strlen(first));

	return 0;
}
