// SPDX-License-Identifier: BSD-3-Clause

/*
 * A minimal cat, through a memory mapping: the file is mapped into the
 * address space with mmap(), and the mapping is handed to write() as if it
 * were a buffer that already holds the whole file.  No read() at all.
 *
 *     ./cat_mmap <file>...
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

/* The same write_all() as in cat_syscall.c. */
static int write_all(int fd, const void *buf, size_t count)
{
	const char *p = buf;
	ssize_t n;

	while (count > 0) {
		n = write(fd, p, count);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		p += n;
		count -= n;
	}

	return 0;
}

/* Copy the file at `path` to standard output.  Returns 0, or -1 on error. */
static int cat_file(const char *path)
{
	struct stat st;
	size_t size;
	void *map;
	int fd, ret = 0;

	fd = open(path, O_RDONLY);
	if (fd < 0) {
		perror(path);
		return -1;
	}

	/* A mapping is as long as it is asked to be: the size comes first. */
	if (fstat(fd, &st) < 0) {
		perror(path);
		ret = -1;
		goto out_close;
	}

	/*
	 * Only a regular file is an array of bytes with a size.  A pipe or a
	 * terminal has no size, and cannot be mapped.
	 */
	if (!S_ISREG(st.st_mode)) {
		fprintf(stderr, "%s: not a regular file\n", path);
		ret = -1;
		goto out_close;
	}
	size = st.st_size;

	/* mmap() refuses a length of 0, and an empty file has nothing to print. */
	if (size == 0)
		goto out_close;

	map = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
	if (map == MAP_FAILED) {
		perror(path);
		ret = -1;
		goto out_close;
	}

	/*
	 * The whole file is in the address space now.  Its pages are read in
	 * from the page cache as write() touches them, not before.
	 */
	if (write_all(STDOUT_FILENO, map, size) < 0) {
		perror("write");
		ret = -1;
	}

	if (munmap(map, size) < 0) {
		perror("munmap");
		ret = -1;
	}

out_close:
	if (close(fd) < 0) {
		perror("close");
		ret = -1;
	}

	return ret;
}

int main(int argc, char *argv[])
{
	int failed = 0;
	int i;

	if (argc < 2) {
		fprintf(stderr, "Usage: %s <file>...\n", argv[0]);
		return 1;
	}

	for (i = 1; i < argc; i++)
		if (cat_file(argv[i]) < 0)
			failed = 1;

	return failed;
}
