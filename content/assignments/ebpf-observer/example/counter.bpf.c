#include "vmlinux.h"
#include <bpf/bpf_helpers.h>

char LICENSE[] SEC("license") = "Dual BSD/GPL";

/* Set by user space before the program is loaded. */
const volatile __u32 target_tgid;

/* A single counter shared with user space. */
struct {
	__uint(type, BPF_MAP_TYPE_ARRAY);
	__uint(max_entries, 1);
	__type(key, __u32);
	__type(value, __u64);
} syscall_count SEC(".maps");

/* Runs every time any thread on the system enters a syscall. */
SEC("tracepoint/raw_syscalls/sys_enter")
int on_sys_enter(void *ctx)
{
	__u32 tgid = bpf_get_current_pid_tgid() >> 32;
	__u32 zero = 0;
	__u64 *count;

	if (tgid != target_tgid)
		return 0;

	count = bpf_map_lookup_elem(&syscall_count, &zero);
	if (count)
		__sync_fetch_and_add(count, 1);
	return 0;
}
