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

/* Replace every `from` in the `len` bytes at `buf` with `to`. */
static void translate(char *buf, size_t len, char from, char to)
{
	size_t i;

	for (i = 0; i < len; i++) {
		if (buf[i] == from)
			buf[i] = to;
	}
}

/*
 * Write all `len` bytes at `buf`, in as many calls as it takes: write()
 * may take fewer bytes than it was given, and says how many it took.
 */
static int write_all(int fd, const char *buf, size_t len)
{
	size_t done = 0;
	ssize_t n;

	while (done < len) {
		n = write(fd, buf + done, len - done);
		if (n < 0)
			return -1;
		done += n;
	}

	return 0;
}

/*
 * Are the two paths names of one file?  Returns 1 if they are, 0 if they
 * are not, or if the second does not exist yet, and -1 on an error.
 *
 * The names say nothing: `notes.txt` and `./notes.txt` are one file, and so
 * are two hard links, or a file and a symbolic link to it.  What a file is
 * known by is the number of its inode, on the device the inode is on.
 */
static int same_file(const char *path_a, const char *path_b)
{
	struct stat a, b;

	if (stat(path_a, &a) < 0) {
		perror(path_a);
		return -1;
	}
	if (stat(path_b, &b) < 0) {
		if (errno == ENOENT)
			return 0;
		perror(path_b);
		return -1;
	}

	return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

/* Two files: a block in, changed, and out to the other file. */
static int translate_copy(const char *in_path, const char *out_path,
			  char from, char to)
{
	char block[BLOCK_SIZE];
	int in, out;
	ssize_t n;

	in = open(in_path, O_RDONLY);
	if (in < 0) {
		perror(in_path);
		goto fail;
	}

	out = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (out < 0) {
		perror(out_path);
		goto fail_in;
	}

	while ((n = read(in, block, BLOCK_SIZE)) > 0) {
		translate(block, n, from, to);
		if (write_all(out, block, n) < 0) {
			perror("write");
			goto fail_out;
		}
	}
	if (n < 0) {
		perror("read");
		goto fail_out;
	}

	if (close(out) < 0) {
		perror("close");
		goto fail_in;
	}
	close(in);

	return 0;

fail_out:
	close(out);
fail_in:
	close(in);
fail:
	return -1;
}

/*
 * One file: a block in, changed, and out over the bytes it came from.
 * The file is opened once, for reading and writing, and is never emptied.
 */
static int translate_in_place(const char *path, char from, char to)
{
	char block[BLOCK_SIZE];
	ssize_t n;
	int fd;

	/* No O_TRUNC: the content of the file is the input. */
	fd = open(path, O_RDWR);
	if (fd < 0) {
		perror(path);
		goto fail;
	}

	while ((n = read(fd, block, BLOCK_SIZE)) > 0) {
		translate(block, n, from, to);

		/*
		 * One file pointer for reading and for writing, and read()
		 * has just moved it past the block: take it back.
		 */
		if (lseek(fd, -n, SEEK_CUR) < 0) {
			perror("lseek");
			goto fail_fd;
		}
		/* The write moves it forward again, to the next block. */
		if (write_all(fd, block, n) < 0) {
			perror("write");
			goto fail_fd;
		}
	}
	if (n < 0) {
		perror("read");
		goto fail_fd;
	}

	if (close(fd) < 0) {
		perror("close");
		goto fail;
	}

	return 0;

fail_fd:
	close(fd);
fail:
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

	/* Before any file is opened for writing: O_TRUNC cannot be undone. */
	same = same_file(argv[3], argv[4]);
	if (same < 0)
		return -1;

	if (same)
		return translate_in_place(argv[3], from, to);

	return translate_copy(argv[3], argv[4], from, to);
}
