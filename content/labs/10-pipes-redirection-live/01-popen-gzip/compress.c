// SPDX-License-Identifier: BSD-3-Clause

/*
 * Write a log, compressed, without a compression library: the lines go to
 * `gzip -c`, started with popen().
 *
 *     ./compress [output.gz]
 *
 * Without an argument, the log goes to the standard output, as it is.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#define LOG_LINES	200000

/*
 * The data: the log of a server that does not exist.  The same lines on
 * every run, so that two outputs can be compared.
 *
 * Returns 0, or -1 if writing failed.
 */
static int write_log(FILE *out)
{
	static const char *const services[] = {
		"sshd", "nginx", "cron", "postgres", "kernel",
	};
	unsigned int seed = 2026;
	unsigned int r;
	long i;

	for (i = 0; i < LOG_LINES; i++) {
		seed = seed * 1103515245 + 12345;
		r = (seed >> 16) & 0x7fff;

		if (fprintf(out, "Dec 14 %02ld:%02ld:%02ld lab10 %s[%u]: request %ld served in %u ms\n",
			    i / 3600 % 24, i / 60 % 60, i % 60,
			    services[r % 5], 1000 + r % 500, i, r % 900) < 0)
			return -1;
	}

	return 0;
}

/* Print the size that the file has at this moment. */
static void print_size(const char *path)
{
	struct stat st;

	if (stat(path, &st) < 0) {
		perror(path);
		return;
	}

	printf("%s: %jd bytes\n", path, (intmax_t) st.st_size);
}

int main(int argc, char *argv[])
{
	if (argc > 2) {
		fprintf(stderr, "Usage: %s [output.gz]\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	if (argc == 1) {
		if (write_log(stdout) < 0 || fflush(stdout) == EOF) {
			perror("write_log");
			return -1;
		}
		return 0;
	}

	/*
	 * TODO 1: build the command line in a buffer, with snprintf(). For
	 * the output `log.gz`, the line is:
	 *
	 *     gzip -c > log.gz
	 *
	 * popen() gives the line to a shell, and the shell does the `>`.
	 */

	/*
	 * TODO 2: start the command with popen(), for writing ("w"), and
	 * check the result.
	 */

	/*
	 * TODO 3: write the log to the FILE that popen() returned, with
	 * write_log(), and check what it returns.
	 */

	/*
	 * TODO 4: close the FILE with pclose() and check the status, as in
	 * the first demo. If the command failed, print a message and return
	 * -1.
	 */

	/* The size of the compressed file, once the command has ended. */
	print_size(argv[1]);

	return 0;
}
