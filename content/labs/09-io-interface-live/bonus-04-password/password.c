// SPDX-License-Identifier: BSD-3-Clause

/*
 * Ask for a new password twice, as passwd does, and say whether the two
 * are the same.  What is typed is not to be shown: for now, it is.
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
 * Print the prompt and read one line from the standard input into
 * `password`, without its newline.
 * Returns 0 on success, -1 if there was nothing to read.
 */
static int read_password(const char *prompt, char *password, size_t size)
{
	int rc = 0;

	/* No newline after the prompt, so nothing would send it by itself. */
	fputs(prompt, stdout);
	fflush(stdout);

	/*
	 * TODO 1: get the settings of the terminal behind the standard
	 * input, and keep them.
	 * TODO 2: give the terminal the same settings with the echo off.
	 */

	if (fgets(password, size, stdin) == NULL)
		rc = -1;
	else
		password[strcspn(password, "\n")] = '\0';

	/*
	 * TODO 3: give the terminal its settings back, whatever fgets() did.
	 * The Enter that ended the password was not shown either.
	 */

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
