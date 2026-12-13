// SPDX-License-Identifier: BSD-3-Clause

/*
 * A command to redirect: it prints numbered lines, the odd ones on the
 * standard output and the even ones on the standard error.
 *
 *     ./noisy [lines]
 */

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
	int lines = 6;
	int i;

	if (argc > 1)
		lines = atoi(argv[1]);

	for (i = 1; i <= lines; i++) {
		if (i % 2 == 1)
			fprintf(stdout, "%d: a result, on the standard output\n", i);
		else
			fprintf(stderr, "%d: a warning, on the standard error\n", i);
	}

	return 0;
}
