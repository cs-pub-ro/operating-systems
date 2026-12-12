#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <linux/types.h>
#include <bpf/libbpf.h>

#include "counter.skel.h"

static volatile sig_atomic_t stopping;

static void on_signal(int sign)
{
	(void)sign;
	stopping = 1;
}

int main(int argc, char **argv)
{
	struct counter_bpf *skel;
	__u64 prev = 0, cur;
	__u32 zero = 0;
	int pid;

	pid = argc == 2 ? atoi(argv[1]) : 0;
	if (pid <= 0) {
		fprintf(stderr, "Usage: %s PID\n", argv[0]);
		return 1;
	}

	/* 1. Open: parse the BPF object embedded in the skeleton. */
	skel = counter_bpf__open();
	if (!skel)
		return 1;

	/* 2. Configure: read-only globals must be set before load. */
	skel->rodata->target_tgid = pid;

	/* 3. Load (kernel verifies the program) and attach to the tracepoint. */
	if (counter_bpf__load(skel) || counter_bpf__attach(skel)) {
		fprintf(stderr, "Failed to load/attach (are you root?)\n");
		counter_bpf__destroy(skel);
		return 1;
	}

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	/* 4. Read the map periodically and print the per-second delta. */
	while (!stopping) {
		sleep(1);
		if (bpf_map__lookup_elem(skel->maps.syscall_count, &zero,
					 sizeof(zero), &cur, sizeof(cur), 0))
			break;
		printf("{\"pid\":%d,\"syscalls_per_sec\":%llu}\n", pid,
			   (unsigned long long)(cur - prev));
		fflush(stdout);
		prev = cur;
	}

	counter_bpf__destroy(skel);
	return 0;
}
