# Demo: How Much a Pipe Holds

A pipe is filled with nobody reading, to see where it stops, and then one more write is made to see what a writer does when the pipe is full.

## Goal

See that the buffer of a pipe has a fixed size, and that a write into a full pipe waits for the reader.

## Background

The buffer of a pipe is in the kernel, and it is a ring buffer of a fixed size.
On Linux `fcntl(fd, F_GETPIPE_SZ)` returns that size, and `ioctl(fd, FIONREAD, &n)` says how many bytes are waiting to be read.

By default a `write()` that finds no room waits.
A descriptor can be told not to wait, with the flag `O_NONBLOCK`: the call then fails at once with `EAGAIN`, *resource temporarily unavailable*, which here means "this would have waited".

The program has two halves.

1. With `O_NONBLOCK` set on the write end, it writes 4,096 bytes at a time until a write fails, and counts.
1. With the flag cleared, it makes one more write of 4,096 bytes, while a child sleeps for a second and then reads 4,096 bytes.
   The write is timed.

## Build and run

```console
make
./pipe-capacity
```

## Results and explanations

```text
$ ./pipe-capacity
pipe() = read end 3, write end 4
fcntl(4, F_GETPIPE_SZ) = 65536: the size of the buffer

1. nobody reads; write 4096 bytes at a time, without waiting
   16 writes went through: 65536 bytes
   write(4) = -1: Resource temporarily unavailable
   ioctl(3, FIONREAD): 65536 bytes wait in the pipe

2. the same write, allowed to wait; a child reads 4096 bytes after a second
   write(4) = 4096, after 1.00 s
```

**The pipe holds 65,536 bytes**: 64 KiB, or 16 pages.
Sixteen writes went in with nobody reading, and all of it is in the kernel, waiting.
The writer did not have to wait for a reader to exist, let alone to read: up to the size of the buffer, a `write()` to a pipe returns at once.

**The seventeenth write had nowhere to go.**
With `O_NONBLOCK` it failed, which is what lets the program count.

**Without the flag, the same write waits.**
It returned after 1.00 seconds, which is when the child took 4,096 bytes out.
The writer was asleep for that second, in the blocked state of lecture 07, and was woken by the reader's `read()`.

This is flow control, and nobody programmed it.
In `producer | consumer`, a producer that is faster than the consumer runs until it is 64 KiB ahead and is then stopped, again and again, at the consumer's pace.
`yes | head -1` relies on it: `yes` writes for ever, and never gets more than 64 KiB ahead of a reader that has stopped reading.

It also sets a trap.
A program that writes a large amount to a child through a pipe, and only afterwards reads the child's answer from another pipe, can stop for good: the child fills the second pipe and waits to write, the parent fills the first and waits to write, and neither reads.
The Python documentation warns about this under `Popen.stdin`, and `communicate()` exists to avoid it.

## Going further

* Change `CHUNK` to 1000 and look at the first half.
  Only 64,000 bytes go in, in 64 writes.
  The buffer is kept as 16 pages of 4,096 bytes, and a write of this size is never split between two pages; work out the 64 from that.
  The second half then never ends: stop it with `Ctrl+C`, and explain why reading 1,000 bytes made no room for 1,000 more.
* Change `CHUNK` to 100,000.
  What does the first non-blocking write return, and why is that not an error?
* Make the pipe larger with `fcntl(pipe_fds[1], F_SETPIPE_SZ, 1024 * 1024)` and run again.
  What is the limit for a process that is not `root`? Look in `/proc/sys/fs/pipe-max-size`.
* Run `yes | sleep 10` and look at `yes` with `ps -o pid,stat,wchan:20,cmd -C yes`.
  What is it doing?
* `man 7 pipe` says that a write of up to `PIPE_BUF` bytes is atomic.
  What does that promise to two processes that write to the same pipe, and what happens to larger writes?

## References

* `man 7 pipe`, under *Pipe capacity*, *PIPE_BUF* and `FIONREAD`
* `man 2 fcntl`, under `F_SETPIPE_SZ` and `F_GETPIPE_SZ`
* The Python [`subprocess`](https://docs.python.org/3/library/subprocess.html#subprocess.Popen.communicate) documentation, on the deadlock that `communicate()` avoids
