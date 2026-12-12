## Task

Complete the TODOs to build a per-process syscall observer:

* `observer.bpf.c` (TODO 1-4): record syscall entry time, compute duration on exit, fill the histogram and error counters.
* `main.c` (TODO 5-6): aggregate the per-CPU stats and compute per-interval deltas.

Build and run (Linux, root):

```console
bazel build //observer
sudo ./bazel-bin/observer/observer <PID>
```

Expected output: one JSON line per second with `syscall_count`, `syscall_errors` and `syscall_duration_histogram`.
Bonus: extend the observer with the metrics below.

## Obeserved metrics per process

### 1. CPU time

* cpu_time_ms: cumulative CPU execution time of the process
* cpu_percent: cpu utilization for most recent sampling interval

CPU time should represent the time during which the process's threads were actually executing on a CPU, rather than the time spent waiting or sleeping.

CPU time should be collected using eBPF scheduling tracepoints, primarily `sched_switch`.

CPU utilization should be calculated by comparing the change in cumulative CPU time against the elapsed wall-clock time between two samples: `cpu_percent = delta_cpu_time / delta_wall_time * 100`

* `delta_cpu_time = cpu_time_ms2 - cpu_time_ms1`
* `delta_wall_time = real_time_ms2 - real_time_ms1` - maybe use `CLOCK_MONOTONIC` or `bpf_ktime_get_ns`

### 2. RSS memory

Measure the resident memory currently used by each process.
RSS represents the amount of physical memory currently resident in RAM and attributed to the process.
The reported value is a snapshot, not a cumulative counter.

### 3. Context switches number

Measure the number of context switches associated with each process.

The implementation should use scheduling tracepoints, primarily `sched_switch`.
For this project, a context switch is counted when a thread belonging to the monitored process stops executing on a CPU and another task is scheduled in its place.
The counter should be aggregated across the process's threads. Its value should correspond to the sampling interval rather than the entire lifetime of the process.

### 4. Thread lifecycle

Monitor the creation and termination of threads belonging to observed processes.

The observer should emit events for:

* `thread_start`: A new thread is created.
* `thread_exit`: A thread terminates.

The implementation should use eBPF scheduling/process lifecycle tracepoints, primarily:

* `sched_process_fork`
* `sched_process_exit`

### 5. CPU runnable delay

Measure how long a thread is ready to execute but waiting for a CPU.

* `runnable_delay_ms`: total runnable waiting time during the sampling interval
* `runnable_delay_histogram_us`: distribution of individual runnable waiting durations

The implementation should use scheduling tracepoints, primarily `sched_wakeup`, `sched_wakeup_new`, and `sched_switch`.
Measure the wait for a CPU in both cases: when a thread becomes ready after waking up, and when the OS interrupts a running thread that still has work to do.
In each case, stop measuring when the thread starts executing again.
Time spent sleeping or waiting for a resource should not be counted as runnable delay.

### 6. Off-CPU time

Measure the time between a thread being switched out and scheduled in again.

* `off_cpu_time_ms`: total off-CPU time during the sampling interval
* `off_cpu_histogram_us`: distribution of individual off-CPU durations

The implementation should use `sched_switch`.
When a thread stops executing, use its reported state to determine whether it is still ready and waiting for a CPU, or is waiting for an event or resource such as input, a lock, or disk I/O.
Off-CPU time alone does not identify the resource being waited on.
Correlate it with syscall activity and, where practical, captured stack traces.

### 7. CPU migrations

* `cpu_migrations`: number of thread migrations between CPUs during the sampling interval

The implementation should use scheduling tracepoints, primarily `sched_migrate_task`, and aggregate across the process's threads.

### 8. Page faults

Measure page faults associated with each process during the sampling interval.

* `page_faults`: total number of page faults
* `minor_page_faults`: faults resolved without backing-store I/O, where classification is available
* `major_page_faults`: faults requiring backing-store I/O, where classification is available
* `page_fault_duration_histogram_us`: distribution of fault handling durations, where supported

Use available kernel fault tracepoints or function probes.
Fault counts should be correlated with latency and process phase, since initialization can produce faults without indicating out of memory issues.

### 9. System call activity

Measure syscall activity per process, grouped by syscall.

* `syscall_count`: number of completed calls during the sampling interval
* `syscall_errors`: number of calls returning an error
* `syscall_duration_histogram_us`: distribution of syscall durations

The implementation should use syscall entry and exit tracepoints and match calls by thread ID.
Syscall duration is elapsed time between entry and exit, including time spent blocked or waiting to be scheduled.

### 10. I/O activity

Measure data movement through files, sockets, and pipes, grouped by resource where available.

* `read_bytes`: bytes successfully read during the sampling interval
* `write_bytes`: bytes successfully written during the sampling interval
* `read_operations`: number of completed read operations
* `write_operations`: number of completed write operations
* `io_errors`: number of failed I/O operations
* `io_duration_histogram_us`: distribution of operation durations

Use syscall entry/exit or appropriate file and socket hooks.
Count bytes from successful return values and avoid counting the same operation at multiple layers.
Derive bytes per second and operations per second from interval counters.

### 11. Block I/O latency

* `block_io_requests`: number of completed block-device requests during the sampling interval
* `block_io_latency_histogram_us`: distribution of request issue-to-completion durations

The implementation should use block request issue and completion tracepoints, correlating events by request identity and handling request reissues.
Completion may execute outside the originating process, so filtering only by the current PID at completion is insufficient.
Attribute requests to a process only where the origin can be established; otherwise report them at device level.

### 12. Optional application metrics

Application-aware probes can extend the observer with message throughput, queue depth, oldest-message age, processing latency, and sequence gaps.
These cannot be reliably inferred from generic kernel activity across shared memory, sockets, pipes, and files.

An application adapter or USDT probes may expose:

* `work_publish(id)`: work becomes available
* `work_start(id)`: a consumer starts processing the work
* `work_finish(id)`: a consumer finishes processing the work

Correlate events by work ID and consumer identity using a common monotonic clock on the same host.
These events allow queue latency, processing time, and publish-to-finish latency to be measured independently of the communication mechanism.
To measure how old a market update is, the observer needs the time it was generated and synchronized clocks between its source and the observer.
To detect missing, duplicate, or out-of-order updates, it needs to understand how the application numbers messages and when those numbers reset.

## Data format

Unless specified otherwise, counters and histograms describe the sampling interval.
CPU time remains cumulative, RSS is a snapshot, and thread lifecycle events are emitted individually.
Collect thread-level state and aggregate process metrics across threads.
Include resource identity for metrics grouped by file, socket, or device where available.

The data will be collected in a `.json` file with following format:

```json
{"timestamp": 1792324800, "event": "event_type", "pid": 123, "cpu_time_ms": 2000, "cpu_percent": 10, "rss_bytes": 249241, "context_switches": 100}
```
