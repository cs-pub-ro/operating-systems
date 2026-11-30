# Demos

The programs and commands run during the lecture, one directory per part.
Each holds the sources, the commands to run, and the question to ask about the result.

| Demo | Shows |
| --- | --- |
| [`00-pitch/`](00-pitch) | The channels of a large program, by type; one line of Python that runs `grep`. |
| [`01-channels/`](01-channels) | The tables of the two processes of a shell pipeline. |
| [`02-stream-block/`](02-stream-block) | A seek on a file, on a pipe and on a terminal; a ring buffer built by hand. |
| [`03-inter-process-channels/`](03-inter-process-channels) | One message through a file, through shared memory and through a pipe. |
| [`04-pipe-ops/`](04-pipe-ops) | A request and a reply through pipes and FIFOs; how much a pipe holds; what a closed end does. |
| [`05-redirect/`](05-redirect) | `>` with `dup2()`; `\|` written out. |

Every demo that has sources builds with `make`.
`utils/utils.h` holds the shared `DIE()` macro.
