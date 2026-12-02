# Demos

The programs and commands demonstrated during the lecture, one directory per part of it.

Each demo is small on purpose: it makes one point, and it is meant to be run rather than read.
The write-up in each directory says what to expect, what actually happens, and why.

| Demo | Part of the lecture | What it shows |
| --- | --- | --- |
| [`00-pitch/`](00-pitch) | [00. Pitch](../README.md#00-pitch-where-does-the-time-go) | Thousands of threads on two dozen CPUs, and the three times of a process: user, system and elapsed. |
| [`01-process-ops/`](01-process-ops) | [01. Processes, recapped](../README.md#01-processes-recapped) | Creating, waiting for and ending a process; zombies and orphans. |
| [`02-copy-on-write/`](02-copy-on-write) | [02. Copy-on-write](../README.md#02-copy-on-write) | What a `fork()` costs, counted in page faults. |
| [`04-thread-states/`](04-thread-states) | [04. Thread states](../README.md#04-thread-states) | The state of every thread, and one thread flipping between `R` and `S`. |
| [`05-context-switch/`](05-context-switch) | [05. The context switch](../README.md#05-the-context-switch) | Voluntary and involuntary switches, counted; 26,865 against 1. |
| [`06-state-transitions/`](06-state-transitions) | [06. Queues, waiting and load](../README.md#06-queues-waiting-and-load) | Time in the ready queue, and the load average. |
| [`07-scheduling-nuts-and-bolts/`](07-scheduling-nuts-and-bolts) | [07. Nuts and bolts](../README.md#07-nuts-and-bolts) | Three groups of CPU hogs at nice -20, 0 and +19. |

Parts 03 and 08 of the lecture, the overview of scheduling and the conclusion, have no demo.

## Running them

Every demo that needs building has a `Makefile`, so `make` inside its directory is enough.
The tools the demos need, beyond a C compiler and `make`, are:

* `ps` (`procps`), to read the state, the times and the switch counters of processes and threads from outside
* `/usr/bin/time` (`time`), to count the context switches of a whole run

Several demos wait at prompts, or keep running, so that `ps` can be run on them from a second terminal; they are marked as such in their READMEs.
`utils/utils.h` holds the `DIE()` macro the C sources share.

The numbers quoted in the write-ups were measured on one machine, with 24 CPUs.
PIDs, thread ids and timings differ from run to run and from machine to machine; the shapes do not.
