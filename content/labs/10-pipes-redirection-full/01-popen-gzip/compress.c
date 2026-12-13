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
#include <sys/wait.h>

#define LOG_LINES	200000
#define COMMAND_LEN	4096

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
	char command[COMMAND_LEN];
	FILE *out;
	int status;
	int rc = 0;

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
	 * The line that the shell will run.  The `>` in it is the shell's
	 * work: popen() starts `sh -c "<line>"`.
	 */
	if (snprintf(command, sizeof(command), "gzip -c > '%s'", argv[1])
	    >= (int) sizeof(command)) {
		fprintf(stderr, "the name of the output is too long\n");
		return -1;
	}

	/* "w": what is written to `out` is the standard input of gzip. */
	out = popen(command, "w");
	if (out == NULL) {
		perror("popen");
		return -1;
	}

	if (write_log(out) < 0) {
		perror("write_log");
		rc = -1;
	}

	/*
	 * pclose() sends what is left in the buffer, closes the pipe, which
	 * is how gzip finds out that the data has ended, and waits for it.
	 */
	status = pclose(out);
	if (status < 0) {
		perror("pclose");
		return -1;
	}
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
		fprintf(stderr, "the command failed: %s\n", command);
		return -1;
	}

	/* gzip has ended: the file is whole. */
	print_size(argv[1]);

	return rc;
}
