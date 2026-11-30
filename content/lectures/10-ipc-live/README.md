# Session 10: Inter-Process Communication

The plan of the tenth lecture, the demos run during it, and the points worth writing down.

This is the page used while the lecture is delivered.
The full version -- the same argument in prose, with the diagrams, the reference output and the reading -- is [`10-ipc-full/`](../10-ipc-full).

Lecture 09 followed a byte from a process to a file: a number, a table, a channel.
This lecture is about channels whose other end is a process: one line of Python that runs `grep` and reads its answer, and what that line, and the `|` and `>` of the shell, make the kernel do.
It is the second lecture on I/O: lecture 09 was the interface and the file, this one is communication on one machine, and lecture 11 is the network.

## What the lecture answers

1. **How does one program run another and read what it prints?**
   Through two pipes that neither program made: the lecture is about who did, and how.
1. **What does it take for two processes to share a channel?**
   An entry in each of their descriptor tables, leading to the same channel.
1. **How does the data move through a channel?**
   It stays and has positions, a block channel; or it passes, in order and once, a stream channel, made of a ring buffer.
1. **Why not talk through a file, or through memory?**
   Both carry the bytes and neither says when; a channel between processes has the kernel do the waiting.
1. **Which channels are there, and what happens at their ends?**
   A pipe, one buffer and one way, found by inheritance or by a path; it holds 64 KiB and tells the reader when every writer is gone.
1. **How do `>` and `|` work, without the programs knowing?**
   The shell changes the descriptor table of the child with `dup2()`, between `fork()` and `exec()`.

## Plan

| Part | Question | Demo | Figure |
| --- | --- | --- | --- |
| 00. Pitch | How does Python talk to `grep`? | [`00-pitch/`](demos/00-pitch) | [the storyline](media/00-pitch/storyline.svg), [two processes, two pipes](media/00-pitch/popen.svg) |
| 01. Channels, where we left them | What do two processes need to share? | [`01-channels/`](demos/01-channels) | [two tables, one channel](media/01-channels/two-tables.svg) |
| 02. Stream and block channels | How does the data move? | [`02-stream-block/`](demos/02-stream-block) | [block and stream](media/02-stream-block/stream-vs-block.svg), [a ring buffer](media/02-stream-block/ring-buffer.svg) |
| 03. Inter-process channels | Why not a file, or memory? | [`03-inter-process-channels/`](demos/03-inter-process-channels) | [three ways](media/03-inter-process-channels/three-ways.svg), [two endpoints and a buffer](media/03-inter-process-channels/send-receive.svg) |
| 04. Pipes and buffers | One buffer or four, and what an end does when it closes? | [`04-pipe-ops/`](demos/04-pipe-ops) | [one buffer, or four](media/04-pipe-ops/pipe-vs-socket.svg), [creating and attaching](media/04-pipe-ops/attach.svg), [when an end closes](media/04-pipe-ops/pipe-ends.svg) |
| 05. Redirection | How do `>` and `\|` work? | [`05-redirect/`](demos/05-redirect) | [`ls > out.txt`](media/05-redirect/redirection.svg), [the pipe operator](media/05-redirect/pipe-operator.svg) |
| 06. Conclusion | What should survive the week? | -- | -- |

## Storyline / Narrative

The lecture follows one thread from start to finish, and the figure below walks through it, station by station: [the storyline](media/00-pitch/storyline.svg).

1. **The hook:** a dozen lines of Python that search text without searching anything.
   They run `grep`, hand it three lines, and print the two that come back; where were the lines, on the way?
1. **Where we left off:** a number, an index in a table, a channel in the kernel.
   An entry in my table and an entry in yours, leading to one channel: what I write, you read.
1. **Data that stays:** a file has positions; go back, and read the same four bytes twice.
   A block channel, with a buffer that is a copy of the disk.
1. **Data that passes:** the same program behind a pipe: *illegal seek*, and the next four bytes.
   A stream channel: in order, once, and nothing behind the buffer.
1. **The ring buffer:** eight bytes, an index to put at, an index to take from.
   The receiver sleeps when it is empty, the sender when it is full; fourteen bytes go through eight slots, in order.
1. **Who tells you?** Two processes could share a file, or memory.
   Nine million reads, or two thousand million looks at a flag, to get one message: the bytes were never the problem.
1. **Two endpoints:** through a pipe, one `read()` and no processor time.
   A ring buffer in the kernel, an endpoint in each process, send and receive, and the kernel does the waiting.
1. **One buffer, or four:** a pipe goes one way, and a conversation takes two.
   A socket has a buffer for each direction at each end; sockets are next week.
1. **Finding the other end:** a pipe is inherited, a FIFO has a path, a network socket has addresses and ports.
   The kind of name decides how far apart the two can be.
1. **When an end closes:** 64 KiB, then the writer waits. When every write end is closed, `read()` returns 0.
   Keep your own copy open by mistake, and you wait for yourself, for ever.
1. **Rewiring the table:** `printf()` writes to 1, and 1 is whatever the table says; `dup2()` changes it.
   In a child, between `fork()` and `exec()`: that is `>`. With a pipe and two children: that is `|`.
1. **What should survive the week:** processes talk through a buffer the kernel keeps, with an end in each of their tables.
   Whoever sets up the tables decides who talks to whom; the programs only read and write.

## Points to capture

Ten things to have in your notes when you leave.

1. **Two processes communicate** when entries of their descriptor tables lead to the same channel.
1. **Block channel:** data stays and has positions; seek works. Files, directories, disks. **Stream channel:** data passes, in order, once; no seek. Pipes, FIFOs, sockets, terminals.
1. **Ring buffer:** an array, a send index, a receive index, a count. Full: the sender sleeps. Empty: the receiver sleeps.
1. **A file or shared memory** carries data between processes and does not say when it arrived; the processes must add their own notification.
1. **Inter-process channel:** two endpoints, a buffer in the kernel, send and receive (`write()` and `read()` on a pipe). The kernel does the waiting and the waking.
1. **Pipe:** one buffer, one direction, two ends. **Sockets:** four buffers, both directions.
1. **Finding the channel:** a pipe is inherited through `fork()`; a FIFO and a Unix socket have a path; a network socket has addresses and ports.
1. **A pipe holds 64 KiB.** A write to a full pipe waits; a read from an empty pipe waits.
1. **`read()` returns 0 when every write end is closed;** a write with no read end open gets `SIGPIPE`. Close the ends you do not use, in every process.
1. **Redirection:** `dup2(old, new)` makes entry `new` point where entry `old` points. The shell does it in the child, after `fork()` and before `exec()`. `a | b` is `pipe()`, two `fork()`s, a `dup2()` in each child, every other copy closed, two `exec()`s.

## Demos

Each directory below holds the sources, the commands to run and the question to ask about the result.

| Demo | Shows |
| --- | --- |
| [`00-pitch/socket-pipe-fds`](demos/00-pitch/socket-pipe-fds) | A chat application: 13 of its first 39 channels lead to other processes. |
| [`00-pitch/subprocess-popen`](demos/00-pitch/subprocess-popen) | Python sends three lines to `grep` and gets two back, through two pipes. |
| [`01-channels/pipeline-fds`](demos/01-channels/pipeline-fds) | `sleep 60 \| sleep 60`: one pipe, at entry 1 of one process and entry 0 of the other. |
| [`02-stream-block/seek`](demos/02-stream-block/seek) | A file: "0123", "0123". A pipe: "0123", *illegal seek*, "4567". |
| [`02-stream-block/ring-buffer`](demos/02-stream-block/ring-buffer) | Fourteen bytes through a buffer of eight, in order. |
| [`03-inter-process-channels/three-ways`](demos/03-inter-process-channels/three-ways) | One message: 9 million reads, 2,000 million looks at a flag, or 1 read. |
| [`04-pipe-ops/pipe`](demos/04-pipe-ops/pipe) | A request and a reply between a parent and its child, through two pipes. |
| [`04-pipe-ops/fifo`](demos/04-pipe-ops/fifo) | The same between two programs that share only two names. |
| [`04-pipe-ops/pipe-capacity`](demos/04-pipe-ops/pipe-capacity) | 65,536 bytes go in; the next write waits one second, for the reader. |
| [`04-pipe-ops/pipe-ends`](demos/04-pipe-ops/pipe-ends) | `read()` returns 0; or waits for ever; and a writer killed by `SIGPIPE`. |
| [`05-redirect/redirect-stdout`](demos/05-redirect/redirect-stdout) | `puts()` lands in a file; `ls > out.txt` by hand. |
| [`05-redirect/implement-pipe`](demos/05-redirect/implement-pipe) | `./writer \| ./reader` by hand, and the same system calls from the shell. |

## Slides

The deck delivered in the room is [`slides/ipc-live.html`](slides/ipc-live.html), rendered from [`slides/ipc-live.qmd`](slides/ipc-live.qmd).
It is deliberately thin: the diagrams, the demo results, and nothing that is better said than read.
The [full deck](../10-ipc-full/slides) carries the same structure with the detail filled in.
