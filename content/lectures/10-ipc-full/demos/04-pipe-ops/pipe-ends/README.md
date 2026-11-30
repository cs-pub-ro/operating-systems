# Demo: When an End of a Pipe Closes

Four short scenarios on what `read()` and `write()` do when the other end of a pipe is closed, and when it only seems to be.

## Goal

See how a reader learns that there will be no more data, why a forgotten descriptor makes it wait for ever, and what happens to a writer that has no reader.

## Background

A pipe has two ends, and each end can be open in several descriptors, in one process or in several: `fork()` copies them, and so does `dup()`.
The kernel counts the descriptors open on each end, and behaves differently when a count reaches zero.

| Situation | What the kernel does |
| --- | --- |
| a `read()`, data in the pipe | returns the data |
| a `read()`, the pipe empty, a write end open somewhere | waits |
| a `read()`, the pipe empty, **no** write end open | returns 0 |
| a `write()`, a read end open somewhere | puts the data in the pipe, waiting if it is full |
| a `write()`, **no** read end open | sends `SIGPIPE` to the writer; if that is ignored, fails with `EPIPE` |

The program runs four scenarios.
In the first two a parent writes `abc` and closes its write end, and a child reads until `read()` returns 0.
In the last two there is no reader at all, and a child writes.

## Build and run

```console
make
./pipe-ends
```

Scenario 2 takes two seconds, on purpose.

## Results and explanations

```text
$ ./pipe-ends
1. the writer closes its end
   [writer] write(4) = 3, close(4)
   [reader] read(3) = 3: abc
   [reader] read(3) = 0: every write end is closed
2. the same, but the reader kept its copy of the write end
   [writer] write(4) = 3, close(4)
   [reader] read(3) = 3: abc
   [reader] read(3) ... still waiting after 2 seconds
3. nobody has the read end open, and the writer writes
   [writer] killed by signal 13: Broken pipe
4. the same, with SIGPIPE ignored
   [writer] write(4) = -1: Broken pipe
```

### 1. The end of a stream

The reader's first `read()` returns the three bytes.
Its second finds the pipe empty and no write end open anywhere, and returns 0.

On a file, a `read()` of 0 means that the file pointer has reached the size.
A pipe has neither, and 0 means that nobody is left who could write.
It is the only way a stream ends, and every program that reads "until the end of the input" depends on it: `cat`, `sort`, `wc`, a `while (read(...) > 0)` loop.

The data written before the close is not lost.
The writer closed with `abc` still in the pipe, and the reader got it first and the 0 afterwards.

### 2. The descriptor that was forgotten

The only difference from scenario 1 is one line: the child does not call `close(pipe_fds[1])`.

After `fork()` there are two descriptors on the write end, the parent's and the child's.
The parent closes its own, and the count goes from 2 to 1.
The pipe still has a writer, the reader itself, and the kernel cannot know that this process will never write.
So the second `read()` waits, for data that nobody is going to send.

Nothing fails.
There is no error message and no crash: a process sits in `read()`, and everything downstream of it waits too.
The program gives up after two seconds, and reports it; a real program would hang.

This is the most common mistake in code that uses pipes, and it is why the rule is stated so firmly: **close the ends you do not use, in every process, as soon as you have them.**

### 3 and 4. A writer with no reader

Here the read end is closed before anybody writes.

With nothing arranged, the writer is killed by signal 13, `SIGPIPE`, at its first `write()`.
It never sees the call return, which is why scenario 3 prints no line from the writer itself, only what its parent learned from `waitpid()`.

With `SIGPIPE` ignored, the call returns -1 with `EPIPE`, *broken pipe*, and the writer can decide what to do.

Ending the writer is a strange default until you look at a pipeline.
In `yes | head -1`, `head` prints one line and exits, which closes the read end.
`yes` has no reason to check whether anybody is listening, and no need to: its next `write()` ends it.
A program that must survive a reader going away, a server for instance, ignores `SIGPIPE` and handles `EPIPE`.

## Going further

* Run `yes | head -1; echo "${PIPESTATUS[@]}"`.
  What is the exit status of `yes`, and how is it related to 13?
* In scenario 1, make the writer `sleep(1)` between `write()` and `close()`.
  What does the reader do during that second?
* In scenario 2, where is the child while it waits?
  Add a `sleep` before the `kill()` and look with `ps -o pid,stat,wchan:20,cmd`, and at `/proc/<PID>/fd`.
* Run `strace -f -e trace=read,write,close ./pipe-ends` and find, for scenario 2, the `close()` that is missing.
* A parent creates a pipe and then three children that all read from it, and writes one message.
  Who gets it? What does that say about pipes and broadcasting?

## References

* `man 7 pipe`, under *I/O on pipes and FIFOs*
* `man 7 signal`, under `SIGPIPE`; `man 2 write`, under `EPIPE`
* Kerrisk, *The Linux Programming Interface*, section 44.2, *Creating and using pipes*, on closing unused descriptors
