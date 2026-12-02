// SPDX-License-Identifier: BSD-3-Clause

/*
 * List a directory, like ls -la without the owner and the date: for every
 * entry its type and permissions, its size and its name.
 *
 *     ./ls [directory]
 *     ./ls /etc
 */

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>

/* The length of "drwxr-xr-x", and room for the NUL after it. */
#define MODE_LEN	11

/* The letter ls shows for the type of a file. */
static char type_letter(mode_t mode)
{
	if (S_ISREG(mode))
		return '-';
	if (S_ISDIR(mode))
		return 'd';
	if (S_ISLNK(mode))
		return 'l';
	if (S_ISCHR(mode))
		return 'c';
	if (S_ISBLK(mode))
		return 'b';
	if (S_ISFIFO(mode))
		return 'p';
	if (S_ISSOCK(mode))
		return 's';

	return '?';
}

/* The type and the nine permission bits, as ls writes them. */
static void mode_string(mode_t mode, char *str)
{
	static const char letters[] = "rwxrwxrwx";
	int i;

	str[0] = type_letter(mode);
	for (i = 0; i < 9; i++)
		str[i + 1] = (mode & (0400 >> i)) ? letters[i] : '-';
	str[MODE_LEN - 1] = '\0';
}

int main(int argc, char *argv[])
{
	char path[PATH_MAX], mode[MODE_LEN];
	struct dirent *entry;
	const char *dirname;
	struct stat st;
	int rc = 0;
	DIR *dir;

	if (argc > 2) {
		fprintf(stderr, "Usage: %s [directory]\n", argv[0]);
		exit(EXIT_FAILURE);
	}
	dirname = argc == 2 ? argv[1] : ".";

	/* A directory is opened and read like a file, with calls of its own. */
	dir = opendir(dirname);
	if (dir == NULL) {
		perror(dirname);
		return -1;
	}

	/* One entry per call, in no particular order, and NULL at the end. */
	while ((entry = readdir(dir)) != NULL) {
		/*
		 * The entry holds a name and little else, and the name is
		 * relative to the directory, not to where the program runs.
		 */
		snprintf(path, sizeof(path), "%s/%s", dirname, entry->d_name);

		/* lstat(): a symbolic link is described, not followed. */
		if (lstat(path, &st) < 0) {
			perror(path);
			rc = -1;
			continue;
		}

		mode_string(st.st_mode, mode);
		printf("%s %10jd %s\n", mode, (intmax_t) st.st_size, entry->d_name);
	}

	closedir(dir);

	return rc;
}
