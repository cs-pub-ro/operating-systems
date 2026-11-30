/* SPDX-License-Identifier: BSD-3-Clause */

/*
 * What the three programs share: the message, how long the sender works
 * before it has something to say, and the clocks the receiver is timed with.
 */

#ifndef THREE_WAYS_H_
#define THREE_WAYS_H_	1

#include <stdio.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

#define MESSAGE		"Hello, process!"
#define MESSAGE_SIZE	sizeof(MESSAGE)

/* The sender is busy with something else for a second before it sends. */
static inline void sender_works(void)
{
	sleep(1);
}

static inline double wall_seconds(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* CPU time this process has used so far, in user mode and in the kernel. */
static inline double cpu_seconds(void)
{
	struct rusage ru;

	getrusage(RUSAGE_SELF, &ru);
	return ru.ru_utime.tv_sec + ru.ru_utime.tv_usec / 1e6 +
	       ru.ru_stime.tv_sec + ru.ru_stime.tv_usec / 1e6;
}

static inline void report(const char *name, const char *message, double wall,
			  double cpu, unsigned long tries, const char *what)
{
	printf("%-18s got \"%s\" after %.2f s: %'13lu %s, %.2f s of CPU\n",
	       name, message, wall, tries, what, cpu);
}

#endif
