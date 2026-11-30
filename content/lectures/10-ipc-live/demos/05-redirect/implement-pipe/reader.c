// SPDX-License-Identifier: BSD-3-Clause

/*
 * Read from the standard input until there is no more, and print what came.
 * The program knows nothing about pipes: it reads from descriptor 0, wherever
 * that leads.
 */

#include <stdio.h>
#include <unistd.h>

#include "utils.h"

int main(void)
{
	char buffer[256];
	size_t total = 0;
	ssize_t n;

	/* A read may bring only a part; 0 says that the other end is closed. */
	while (total < sizeof(buffer) - 1) {
		n = read(0, buffer + total, sizeof(buffer) - 1 - total);
		DIE(n < 0, "read");
		if (n == 0)
			break;
		total += n;
	}
	buffer[total] = '\0';

	printf("Message is: %s\n", buffer);

	return 0;
}
