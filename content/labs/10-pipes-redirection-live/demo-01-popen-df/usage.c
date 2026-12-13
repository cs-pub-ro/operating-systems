// SPDX-License-Identifier: BSD-3-Clause

/*
 * The part of the demo that has nothing to do with running a command: the
 * lines of `df -P` turned into numbers.  It reads from a FILE and does not
 * care what is at the other end of it.
 */

#include <stdio.h>

#include "usage.h"

#define LINE_LEN	1024

/*
 * A line of `df -P` has six columns:
 *
 *     Filesystem  1024-blocks  Used  Available  Capacity  Mounted on
 *     /dev/sda2     101590008  5104   96469520        6%  /
 *
 * The header and the lines with no percentage (`-`) do not match the format,
 * and are skipped.
 */
static int parse_line(const char *line, struct usage *usage)
{
	return sscanf(line, "%255s %*s %*s %*s %d%% %255[^\n]",
		      usage->filesystem, &usage->percent, usage->mount) == 3;
}

int read_usage(FILE *in, struct usage *fullest)
{
	char line[LINE_LEN];
	struct usage usage;
	int count = 0;

	fullest->percent = -1;

	while (fgets(line, sizeof(line), in) != NULL) {
		if (!parse_line(line, &usage))
			continue;
		count++;
		if (usage.percent > fullest->percent)
			*fullest = usage;
	}

	if (ferror(in))
		return -1;

	return count;
}
