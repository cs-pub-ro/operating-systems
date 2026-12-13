/* SPDX-License-Identifier: BSD-3-Clause */

/*
 * What `df -P` prints, read line by line: for every file system, its name,
 * how much of it is used, and where it is mounted.
 */

#ifndef USAGE_H
#define USAGE_H

#include <stdio.h>

#define NAME_LEN	256

struct usage {
	char filesystem[NAME_LEN];
	char mount[NAME_LEN];
	int percent;
};

/*
 * Read the output of `df -P` from `in`, to its end, and keep in `fullest`
 * the file system with the highest percentage of used space.
 *
 * Returns the number of file systems that were read, or -1 if reading failed.
 */
int read_usage(FILE *in, struct usage *fullest);

#endif
