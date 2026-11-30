// SPDX-License-Identifier: BSD-3-Clause

/*
 * Two processes that talk through shared memory.  The sender copies the
 * message into a page both processes have mapped, and raises a flag; the
 * receiver looks at the flag.  Nothing tells the receiver when the flag
 * goes up, so it looks again and again.
 */

#include <locale.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils.h"
#include "three-ways.h"

struct shared {
	atomic_int ready;
	char message[MESSAGE_SIZE];
};

static void sender(struct shared *sh)
{
	sender_works();

	memcpy(sh->message, MESSAGE, MESSAGE_SIZE);
	atomic_store(&sh->ready, 1);
}

int main(void)
{
	unsigned long tries = 0;
	struct shared *sh;
	double start;
	pid_t pid;

	setlocale(LC_NUMERIC, "");

	/* A page that the child made by fork() shares, instead of copying. */
	sh = mmap(NULL, sizeof(*sh), PROT_READ | PROT_WRITE,
		  MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	DIE(sh == MAP_FAILED, "mmap");

	pid = fork();
	DIE(pid < 0, "fork");
	if (pid == 0) {
		sender(sh);
		return 0;
	}

	/* Memory does not wait either: the receiver spins on the flag. */
	start = wall_seconds();
	do {
		tries++;
	} while (!atomic_load(&sh->ready));

	report("via_shared_memory", sh->message, wall_seconds() - start,
	       cpu_seconds(), tries, "looks at a flag");

	wait(NULL);
	munmap(sh, sizeof(*sh));

	return 0;
}
