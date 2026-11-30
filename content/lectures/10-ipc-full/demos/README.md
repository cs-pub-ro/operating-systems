# Demos

The programs and commands run during the lecture, one directory per part.
Each demo has a `README.md` with what it shows, how to build and run it, the output to expect and what the output means.

| Demo | Shows |
| --- | --- |
| [`00-pitch/`](00-pitch) | How many of a program's channels lead to other processes, and one line of Python that runs `grep` and talks to it. |
| [`01-channels/`](01-channels) | The descriptor tables of the two processes of a shell pipeline, with one pipe in both. |
| [`02-stream-block/`](02-stream-block) | One program that can seek on a file and cannot on a pipe or a terminal; a ring buffer built by hand. |
| [`03-inter-process-channels/`](03-inter-process-channels) | One message passed through a file, through shared memory and through a pipe, and what the receiver does while it waits. |
| [`04-pipe-ops/`](04-pipe-ops) | A request and a reply through pipes and through FIFOs; how much a pipe holds; what happens when an end closes. |
| [`05-redirect/`](05-redirect) | The standard output sent to a file with `dup2()`, and the `\|` of the shell written out. |

Every demo that has sources builds with `make`.
`utils/utils.h` holds the shared `DIE()` macro.

The numbers in the READMEs were measured on a laptop with 12 CPUs, running Linux 6.14.
Yours will differ; the order of magnitude between them is what to look at.
