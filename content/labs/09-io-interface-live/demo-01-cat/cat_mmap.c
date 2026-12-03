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
	struct stat st = { 0 };
	size_t size;
	void *map;
	int fd = -1, ret = 0;

	/*
	 * TODO 1: open the file at `path` for reading only, as in
	 * cat_syscall.c, and ask fstat() for its status, into `st`.  If
	 * fstat() fails, leave through `out_close`: the file is open by then.
	 */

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

	/*
	 * TODO 2: map the whole file, `size` bytes from offset 0, for reading
	 * only, as a private mapping, and keep the address in `map`.
	 * `man 2 mmap` has the value that means failure, which is not NULL.
	 */

	/* TODO 3: hand the whole mapping to write_all(), for STDOUT_FILENO. */

	/* TODO 4: unmap it, on the way out of the function. */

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
