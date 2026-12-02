// SPDX-License-Identifier: BSD-3-Clause

/*
 * Copy a file, replacing every occurrence of one character with another,
 * like tr.  The input and the output may be the same file, under one name
 * or under two: the file is then changed where it lies.
 *
 *     ./tr <from> <to> <input> <output>
 *     ./tr a A input.txt output.txt
 *     ./tr a A notes.txt notes.txt
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#define BLOCK_SIZE	4096

/*
 * Are the two paths names of one file?  Returns 1 if they are, 0 if they
 * are not, or if the second does not exist yet, and -1 on an error.
 *
 * TODO 2: comparing the names is not an answer.  Ask the kernel about each
 * path, and compare what makes a file that file.
 */
static int same_file(const char *path_a, const char *path_b)
{
	return strcmp(path_a, path_b) == 0;
}

/*
 * Two files: a block in, changed, and out to the other file.
 * Returns 0 on success, -1 on an error.
 *
 * TODO 1: this is the program of the previous task.  Bring it here.
 */
static int translate_copy(const char *in_path, const char *out_path,
			  char from, char to)
{
	fprintf(stderr, "%s to %s, '%c' to '%c': not written yet\n",
		in_path, out_path, from, to);

	return -1;
}

/*
 * One file: a block in, changed, and out over the bytes it came from.
 * Returns 0 on success, -1 on an error.
 *
 * TODO 3: open the file once, in a way that allows both and destroys
 * nothing.  Reading and writing then share one file pointer.
 */
static int translate_in_place(const char *path, char from, char to)
{
	fprintf(stderr, "%s in place, '%c' to '%c': not written yet\n",
		path, from, to);

	return -1;
}

int main(int argc, char *argv[])
{
	char from, to;
	int same;

	if (argc != 5 || strlen(argv[1]) != 1 || strlen(argv[2]) != 1) {
		fprintf(stderr, "Usage: %s <from> <to> <input> <output>\n", argv[0]);
		fprintf(stderr, "<from> and <to> are one character each\n");
		exit(EXIT_FAILURE);
	}
	from = argv[1][0];
	to = argv[2][0];

	/* Before any file is opened for writing. */
	same = same_file(argv[3], argv[4]);
	if (same < 0)
		return -1;

	if (same)
		return translate_in_place(argv[3], from, to);

	return translate_copy(argv[3], argv[4], from, to);
}
