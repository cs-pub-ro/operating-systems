# Demo: One Message, Three Ways to Pass It

Three programs in which a child sends one message to its parent: through a file, through shared memory, and through a pipe.

## Goal

See that passing the bytes is the easy half of communication, and that the hard half is the receiver knowing when they are there.

## Background

In all three programs the parent is the receiver and the child is the sender, and the child spends one second on something else before it sends.
The parent is timed from the moment it starts waiting to the moment it has the message, and counts what it did in between.

| Program | The sender | The receiver |
| --- | --- | --- |
| `via_file` | writes the message to `channel.dat` | reads the file, and reads it again while it is empty |
| `via_shared_memory` | copies the message into a shared page and sets a flag | looks at the flag, and looks again while it is 0 |
| `via_pipe` | writes the message to a pipe | reads the pipe, once |

The shared page is made with `mmap()` and `MAP_SHARED | MAP_ANONYMOUS` before `fork()`, so the parent and the child see the same memory, where a private mapping would give the child a copy.

Each program prints the wall-clock time until the message arrived, the number of attempts, and the CPU time the receiver used, from `getrusage()`.

## Build and run

```console
make
make run
```

`make run` runs the three programs in order; each can be run alone.

## Results and explanations

```text
$ make run
via_file           got "Hello, process!" after 1.00 s:     9,158,420 read calls, 1.00 s of CPU
via_shared_memory  got "Hello, process!" after 1.00 s: 2,021,910,147 looks at a flag, 1.00 s of CPU
via_pipe           got "Hello, process!" after 1.00 s:             1 read call, 0.00 s of CPU
```

The message arrives after one second every time.
The sender decides that, and the receiver cannot make it come sooner.

**Through the file**, the receiver made nine million system calls.
A file is a block channel, and reading one never waits: an empty file is a file of size 0, and `read()` returns 0 at once to say that there is nothing more.
Nothing in the interface of a file means "wait until somebody writes".
So the receiver asks again, for a whole second, on a processor that could have run something else.

**Through shared memory**, it looked at a flag two thousand million times.
Each look is cheaper than a system call, which is why there are two hundred times more of them, and the second of CPU time is as lost.
Memory has no "wait until somebody writes" either.

**Through the pipe**, the receiver made one call and used no measurable CPU time.
`read()` on an empty pipe does not return: the kernel takes the process off the processor and brings it back when the sender has written.
For that second the receiver was in the blocked state of lecture 07, and cost nothing.

Polling could be made cheaper, with a `usleep()` between attempts.
That trades CPU time for delay: sleep too little and the processor is still busy, sleep too much and the message sits there unnoticed.
The right interval is "until the message arrives", and only something that sees both processes can provide it.

Neither a file nor shared memory is a wrong place to put data.
Shared memory is the fastest way to pass a lot of it, since nothing is copied.
What both lack is the notification, and it can be added: a semaphore, or a mutex and a condition variable as in lab 08, placed in the shared page, gives the receiver something to sleep on.
A pipe comes with it.

## Going further

* Add `usleep(1000)` to the loop of `via_file`.
  How many reads are there now, how much CPU, and by how much is the message late at worst?
* Run `strace -c ./via_file` and `strace -c ./via_pipe`, and compare the two tables.
* Look at `/proc/<PID>/status` of the three receivers while they wait, with a longer `sleep()` in `three-ways.h`: which are in state `R`, and which in state `S`?
* Make `via_shared_memory` sleep properly: put a `sem_t` in `struct shared`, initialize it with `sem_init(&sh->sem, 1, 0)`, and replace the flag.
  What does the report say now?
* In `via_file`, the receiver checks for the whole message, `n < MESSAGE_SIZE`.
  What could it read if it only checked `n > 0`, and the sender wrote the message in two calls?

## References

* `man 2 mmap`, under `MAP_SHARED` and `MAP_ANONYMOUS`
* `man 7 pipe`, `man 2 getrusage`
* `man 7 sem_overview`, `man 3 sem_init`, for semaphores shared between processes
* Kerrisk, *The Linux Programming Interface*, chapter 43, *Interprocess communication overview*
