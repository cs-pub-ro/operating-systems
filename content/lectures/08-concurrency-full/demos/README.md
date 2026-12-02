# Demos

The programs and commands demonstrated during the lecture, one directory per part of it.

Each demo is small on purpose: it makes one point, and it is meant to be run rather than read.
The write-up in each directory says what to expect, what actually happens, and why.

| Demo | Part of the lecture | What it shows |
| --- | --- | --- |
| [`00-pitch/`](00-pitch) | [00. Pitch](../README.md#00-pitch-one-sum-six-programs) | One sum, six programs: one wrong, one fast, three right and slow. |
| [`03-root-causes/`](03-root-causes) | [03. Root causes](../README.md#03-root-causes) | A shared counter on every core and on one core, in three instructions, one, and one with the `lock` prefix. |
| [`04-partitioning-synchronization/`](04-partitioning-synchronization) | [04. Partitioning and synchronization](../README.md#04-partitioning-and-synchronization) | A shared list without and with a lock; threads that wait for each other inside the kernel. |
| [`05-synchronization-problems/`](05-synchronization-problems) | [05. Problems with synchronization](../README.md#05-problems-with-synchronization) | What a lock costs, a deadlock, and a race the locks did not prevent. |

Parts 01, 02 and 06 of the lecture, the reminder, the definitions and the conclusion, have no demo.

## Running them

Every demo builds with `make` inside its directory.
The tools the demos need, beyond a C compiler and `make`, are:

* `taskset` (`util-linux`), to keep a program on one core
* `objdump` (`binutils`), to read the instructions an increment was compiled to
* `ps` (`procps`) and `gdb`, to look at the threads of a program that has stopped

`utils/utils.h` holds the `DIE()` macro the C sources share.

The numbers quoted in the write-ups were measured on one machine, with 24 CPUs.
Timings and the number of lost updates differ from run to run and from machine to machine; the shapes do not.
