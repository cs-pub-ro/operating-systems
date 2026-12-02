// SPDX-License-Identifier: BSD-3-Clause

/*
 * List a directory, like ls -la without the owner and the date: for every
 * entry its type and permissions, its size and its name.
 *
 *     ./ls [directory]
 *     ./ls /etc
 *
 * For now the program prints one line, about the directory itself.
 */

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>

/* The length of "drwxr-xr-x", and room for the NUL after it. */
#define MODE_LEN	11

/*
 * The type and the nine permission bits, as ls writes them.
 *
 * TODO 1: only a directory is recognized, and no permission is looked at.
 * Give every type its letter, and every bit that is set its r, w or x.
 */
static void mode_string(mode_t mode, char *str)
{
	int i;

	str[0] = S_ISDIR(mode) ? 'd' : '?';
	for (i = 1; i < MODE_LEN - 1; i++)
		str[i] = '?';
	str[MODE_LEN - 1] = '\0';
}

int main(int argc, char *argv[])
{
	char mode[MODE_LEN];
	const char *dirname;
	struct stat st;

	if (argc > 2) {
		fprintf(stderr, "Usage: %s [directory]\n", argv[0]);
		exit(EXIT_FAILURE);
	}
	dirname = argc == 2 ? argv[1] : ".";

	/*
	 * TODO 2: open the directory and go through its entries, with
	 * opendir(), readdir() and closedir().  Print the name of each.
	 */

	/*
	 * TODO 3: ask about every entry what is asked here about the
	 * directory, and print a line like this one for each.  An entry is a
	 * name inside the directory, and a symbolic link is an entry of its
	 * own, not the file it points to.
	 */
	if (lstat(dirname, &st) < 0) {
		perror(dirname);
		return -1;
	}

	mode_string(st.st_mode, mode);
	printf("%s %10jd %s\n", mode, (intmax_t) st.st_size, dirname);

	return 0;
}
