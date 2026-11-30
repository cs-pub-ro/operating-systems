# Storyline: Inter-Process Communication

The planned narrative of the live delivery, one thread from start to finish.
The figure walks through it, station by station: [the storyline](media/00-pitch/storyline.svg).

![The storyline](media/00-pitch/storyline.svg)

1. **The hook:** a Python program of a dozen lines that searches text without searching anything.
   It runs `grep`, hands it three lines, and prints the two that come back.
   Two processes, and lecture 04 said that neither can touch a byte of the other.
   So where were the lines, on the way?
   And how did `grep`, the plain `grep` of every day, come to be listening to a Python program?
   That is the lecture.
1. **Where we left off.**
   A process holds a number.
   The number is an index in a table the kernel keeps for it, and the entry points to a channel.
   `fork()` copies the table, and several entries can lead to one channel.
   Put those together: an entry in my table and an entry in yours, leading to the same channel.
   What I write, you read.
1. **Data that stays.**
   A file has positions.
   You can go back, read the same four bytes twice, jump to the end.
   The data sits there, and the buffer the kernel keeps is a copy of the disk, to save trips.
   Call it a block channel.
1. **Data that passes.**
   Now the same program, with a pipe in front of it.
   Go back: *illegal seek*.
   Read again: you get the next four bytes, because the first four are gone.
   A terminal does the same.
   In order, and once: a stream channel, and there is nothing behind its buffer.
1. **The ring buffer.**
   So the buffer is the channel, and we can build one: eight bytes, an index to put at, an index to take from.
   The receiver comes too early and sleeps.
   The sender fills eight slots and sleeps.
   Then the ninth byte lands in slot 0, where the first one was, and the message still comes out in order.
   Fourteen bytes through eight slots.
1. **Who tells you?**
   Two processes could just share a file, or a piece of memory.
   Try it: the sender needs a second.
   Through a file, the receiver calls `read()` nine million times before the message is there.
   Through memory, it looks at a flag two thousand million times.
   A whole processor, for a whole second, asking "now? now?".
   The bytes were never the problem; knowing when was.
1. **Two endpoints.**
   Through a pipe: one `read()`, and no processor time at all.
   A channel made for processes is a ring buffer in the kernel with an endpoint in each process, and two operations: send and receive.
   The kernel puts you to sleep when there is nothing, and wakes you when there is.
   The mutex and the condition variables of the hand-made buffer are on the other side of the system call now, where you cannot get them wrong.
1. **One buffer, or four.**
   A pipe is one buffer and one direction; a conversation takes two pipes.
   A socket has a buffer for sending and one for receiving, at each end: four buffers, both directions.
   Sockets are next week.
1. **Finding the other end.**
   One process creates the channel, and the other has to say which one it means.
   A pipe has no name: you get it by being born with it.
   A FIFO has a path, and any process can open it.
   A network socket has addresses and ports, and the other process can be anywhere.
   The kind of name decides how far apart you can be.
1. **When an end closes.**
   A pipe holds 64 KiB, and then the writer waits: nobody programmed that, and it is what stops `yes`.
   A stream has no size, so how does a reader know it is over?
   When every write end is closed, `read()` returns 0.
   Every one: keep your own copy open by mistake, and you wait for yourself, for ever, with no error.
   And a writer with no reader is killed, which is exactly what `yes | head -1` needs.
1. **Rewiring the table.**
   `printf()` writes to 1, and 1 is whatever the table says.
   `dup2()` changes what the table says.
   Do it in a child, after `fork()` and before `exec()`, and the program that starts never knows: that is `>`.
   Make a pipe first, do it in two children, close every spare copy: that is `|`.
   Trace our twenty lines and trace the shell, and the system calls are the same, line for line.
1. **What should survive the week:** processes talk through a buffer the kernel keeps, with an end in each of their tables.
   The kernel makes each wait for the other.
   And whoever sets up the tables decides who talks to whom, while the programs only read and write.
   The line of Python did all of it: two pipes, a child, two `dup2()`s, an `exec()`.
   Next time: channels that leave the machine.

## How the stations map onto the lecture

| Stations | Part |
| --- | --- |
| 1 | 00. Pitch |
| 2 | 01. Channels, where we left them |
| 3, 4, 5 | 02. Stream and block channels |
| 6, 7 | 03. Inter-process channels |
| 8, 9, 10 | 04. Pipes and buffers |
| 11 | 05. Redirection |
| 12 | 06. Conclusion |

Stations 5, 7 and 10 are one idea seen three times: the buffer built by hand, the same buffer in the kernel, and the same buffer measured, with its 64 KiB and its sleeping writer.
Say so each time, and the second and third cost nothing.

Station 6 ends on a problem and station 7 opens with its answer; do not let the break fall between them.
The break belongs after station 7, when the channel has been defined and before its kinds are listed.

Station 10 sets up station 11.
The forgotten write end is a curiosity in part 04, and in part 05 it is the reason the shell closes its two descriptors; go back to it by name.

Station 1 is resolved at station 11, and station 12 says so.
Unlike the pitch of lecture 09, this one is answered in full: put the `lsof` listing of the two processes back on the screen at the end, and read it again.
