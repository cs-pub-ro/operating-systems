# Example: syscall counter

A minimal eBPF program that counts the system calls made by a process.
Read it before starting the observer: it uses the same building blocks.

| File | Role |
| ---- | ---- |
| `counter.bpf.c` | kernel side: runs on every `sys_enter` and increments a counter in a map |
| `main.c` | user side: loads the program, reads the map every second |
| `BUILD.bazel` | generates `vmlinux.h`, compiles the BPF object, generates the skeleton |

## Build pipeline

```text
vmlinux.h ─┐
           ├─ clang -target bpf ─► counter.bpf.o ─ bpftool gen skeleton ─► counter.skel.h ─► main.c ─► counter
counter.bpf.c
```

The **skeleton** (`counter.skel.h`) is generated code that embeds the BPF object and exposes:

* `counter_bpf__open()` / `__load()` / `__attach()` / `__destroy()`
* `skel->rodata->target_tgid`: read-only globals, set before load
* `skel->maps.syscall_count`: the maps, used with `bpf_map__lookup_elem()`

## Run

```console
bazel build //example:counter
sleep 100 &                                         # a quiet process
sudo ./bazel-bin/example/counter $!                 # expect ~0 syscalls/sec
sudo ./bazel-bin/example/counter $(pgrep -n bash)   # type in that shell
```

## Things to try

* Print the counter from the kernel with `bpf_printk()` and read it with `sudo cat /sys/kernel/tracing/trace_pipe`.
* Count only `write` calls: use `struct trace_event_raw_sys_enter *ctx` and check `ctx->id` (see `ausyscall --dump` or `/usr/include/asm-generic/unistd.h`).
* Also attach to `raw_syscalls/sys_exit` and count failed syscalls (`ctx->ret < 0`).

The observer extends exactly this: a second tracepoint (`sys_exit`), a hash map keyed by thread, and a per-CPU map for the stats.
