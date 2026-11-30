# Demo: The Pipe Operator, Written Out

Three programs: one writes to its standard output, one reads its standard input, and a third connects them the way a shell does for `|`.

## Goal

See that `a | b` is one pipe, two children, a `dup2()` in each, and every other copy of the pipe closed, and that neither `a` nor `b` takes any part in it.

## Background

| Program | What it does |
| --- | --- |
| `writer` | writes `Hello, world!` to descriptor 1 |
| `reader` | reads descriptor 0 until `read()` returns 0, and prints `Message is:` with what it read |
| `manager` | creates a pipe and two children, connects the first child's entry 1 and the second child's entry 0 to the pipe, and runs `writer` and `reader` in them |

`writer` and `reader` work on their own.
`./writer` prints the message on the terminal, `./reader` waits for you to type, and `./writer | ./reader` in a shell connects them.
`manager` replaces the shell in that last command.

The calls it needs were all met already.

| Call | From | What it gives |
| --- | --- | --- |
| `pipe()` | part 04 | a pipe, with both ends in this process |
| `fork()` | lecture 06 | a child with a copy of the table, and so of both ends |
| `dup2()` | the [redirect demo](../redirect-stdout) | an end of the pipe at entry 0 or 1 |
| `exec()` | lecture 06 | another program, with the table as it was left |

`manager` reports its steps on the standard error.

## Build and run

```console
make
./writer
./writer | ./reader
./manager
```

## Results and explanations

```text
$ ./writer | ./reader
Message is: Hello, world!
$ ./manager
[manager 779402] pipe() = read end 3, write end 4
[./writer 779403] dup2(4, 1), close(3), close(4), exec
[./reader 779404] dup2(3, 0), close(3), close(4), exec
Message is: Hello, world!
[manager 779402] both children ended
```

The same result, by hand.

1. **`pipe()`.**
   The manager has the read end at 3 and the write end at 4.
1. **`fork()`, twice.**
   Each child starts with a copy of the manager's table: 0, 1 and 2 to the terminal, 3 and 4 to the pipe.
   There are now three descriptors on each end of the pipe.
1. **`dup2()`, in each child.**
   The first child points its entry 1 at the write end; the second points its entry 0 at the read end.
1. **`close()`, everywhere.**
   Each child closes its entries 3 and 4, which it no longer needs: the end it uses is at 0 or 1 now.
   The manager closes its own 3 and 4, since it uses neither end.
   One descriptor is left on each end.
1. **`exec()`, in each child.**
   `writer` starts with a pipe at entry 1, and `reader` with the same pipe at entry 0.

`reader` reads until `read()` returns 0, and that happens when every write end is closed.
`writer` holds the last one, at its entry 1, and when `writer` ends the kernel closes it.
`reader` gets the 0, prints, and ends.

### The same, by the shell

`strace` can follow both, with `-f` to follow the children and `-o` to keep the trace out of the way of the output.

```text
$ strace -f -o trace.txt -e trace=pipe2,clone,dup2,execve ./manager
[...]
$ cat trace.txt
781123 execve("./manager", ["./manager"], 0x7ffdc839d388 /* 55 vars */) = 0
781123 pipe2([3, 4], 0)                 = 0
781123 clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, child_tidptr=0x7fc03833ea10) = 781124
781123 clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, child_tidptr=0x7fc03833ea10) = 781125
781124 dup2(4, 1)                       = 1
781124 execve("./writer", ["./writer"], 0x7ffd28b59f38 /* 55 vars */ <unfinished ...>
781125 dup2(3, 0)                       = 0
781125 execve("./reader", ["./reader"], 0x7ffd28b59f38 /* 55 vars */ <unfinished ...>
781124 <... execve resumed>)            = 0
781125 <... execve resumed>)            = 0
781124 +++ exited with 0 +++
781123 --- SIGCHLD {si_signo=SIGCHLD, si_code=CLD_EXITED, si_pid=781124, si_uid=1000, si_status=0, si_utime=0, si_stime=0} ---
781125 +++ exited with 0 +++
781123 --- SIGCHLD {si_signo=SIGCHLD, si_code=CLD_EXITED, si_pid=781125, si_uid=1000, si_status=0, si_utime=0, si_stime=0} ---
781123 +++ exited with 0 +++
```

```text
$ strace -f -o trace.txt -e trace=pipe2,clone,dup2,execve bash -c './writer | ./reader'
Message is: Hello, world!
$ cat trace.txt
781057 execve("/usr/bin/bash", ["bash", "-c", "./writer | ./reader"], 0x7ffc00e51128 /* 55 vars */) = 0
781057 pipe2([3, 4], 0)                 = 0
781057 clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, child_tidptr=0x77f115c41a10) = 781058
781057 clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, child_tidptr=0x77f115c41a10) = 781059
781058 dup2(4, 1)                       = 1
781058 execve("./writer", ["./writer"], 0x59ee72d2df70 /* 55 vars */ <unfinished ...>
781059 dup2(3, 0)                       = 0
781059 execve("./reader", ["./reader"], 0x59ee72d2df70 /* 55 vars */ <unfinished ...>
781058 <... execve resumed>)            = 0
781059 <... execve resumed>)            = 0
781058 +++ exited with 0 +++
781059 +++ exited with 0 +++
781057 --- SIGCHLD {si_signo=SIGCHLD, si_code=CLD_EXITED, si_pid=781058, si_uid=1000, si_status=0, si_utime=0, si_stime=0} ---
781057 +++ exited with 0 +++
```

Line for line the same calls, with the same arguments: `pipe2()`, two `clone()`s, `dup2(4, 1)` and `execve("./writer")` in one child, `dup2(3, 0)` and `execve("./reader")` in the other.
`pipe()` and `fork()` are the C library's names; `pipe2()` and `clone()` are the system calls behind them.

An interactive shell, the one you type in, makes a second pipe as well, which it uses to make the children wait until it has finished setting up the job; the rest is as above.

That is all `|` is.
`writer` and `reader` were compiled before anybody decided to connect them, and neither contains the word "pipe".

## Going further

* In `manager.c`, remove the two `close()` calls that the manager makes for itself, after the two `spawn()` calls.
  Run it, and explain what you see with the [pipe-ends demo](../../04-pipe-ops/pipe-ends), scenario 2.
  Which process is waiting, in which call, and for whom?
* Make `manager` run `ls | wc -l`: `execlp()` in place of `execl()`, and arguments.
* Add `close` to the list given to `strace -e trace=` and find, in the trace of the shell, where it closes its own two ends.
* Extend `manager` to three programs and two pipes: `ls | sort -r | head -3`.
  How many `close()` calls does each process need?
  This is the heart of the minishell assignment.
* Trace `python3 ../../00-pitch/subprocess-popen/run_grep_input.py` the same way, with `vfork` and `clone3` added to the list.
  Find the two pipes and the two `dup2()` calls of the pitch.

## References

* `man 2 pipe`, `man 2 dup`, `man 2 fork`, `man 2 execve`, `man 2 waitpid`
* `man 1 bash`, under *Pipelines*
* Kerrisk, *The Linux Programming Interface*, section 44.4, *Using pipes to connect filters*
* Stevens and Rago, *Advanced Programming in the UNIX Environment*, section 15.2, *Pipes*
