// SPDX-License-Identifier: BSD-3-Clause

/*
 * Write a message to the standard output.  The program knows nothing about
 * pipes: it writes to descriptor 1, wherever that leads.
 */

#include <unistd.h>

#include "utils.h"

static const char message[] = "Hello, world!";

int main(void)
{
	ssize_t n;

	n = write(1, message, sizeof(message) - 1);
	DIE(n < 0, "write");

	return 0;
}
