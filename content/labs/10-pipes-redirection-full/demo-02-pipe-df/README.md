# Demo 02: The Same, Without popen()

**Tools:** GCC, Make, df, strace

**Directory**: `demo-02-pipe-df/`

## Goal

Reference implementation of the first demo with the work of `popen()` done by hand: `pipe()`, `fork()`, `dup2()`, `execvp()`, and no shell.
These four calls, in this order, are how every program that starts another one and talks to it does so.

## Background

```c
int pipe(int fds[2]);
int dup2(int oldfd, int newfd);
```

`pipe()` creates a pipe and stores two descriptors: `fds[0]` to read from it and `fds[1]` to write to it.
What is written to the second comes out of the first, in order.

After `fork()`, the child has a copy of the descriptor table, so both processes have both ends.
The plan is for the child to write and for the parent to read, so each closes the end it does not use.

`dup2(fds[1], 1)` makes descriptor 1 lead to the write end of the pipe.
The program that is started next writes its output to descriptor 1 as always, and the output goes into the pipe.
The descriptors stay as they are across `exec()`.

Lecture 10 shows the same calls in `demos/05-redirect/`, where the standard output goes to a file and where two commands are joined; here one command is read by the program that started it.

Files:

* `df_pipe.c` - the solution.
* `usage.c`, `usage.h` - the same `read_usage()` as in the first demo.
* `test.sh` - the checks of the first demo, with a time limit on each run.

## Build & Run

```console
make
./df_pipe
```

```text
12 file systems; the fullest is efivarfs, on /sys/firmware/efi/efivars: 55% used
```

## Results and Explanations

### TODO 1: the pipe and the child

```C
if (pipe(fds) < 0) {
	perror("pipe");
	return -1;
}

pid = fork();
if (pid < 0) {
	perror("fork");
	close(fds[0]);
	close(fds[1]);
	return -1;
}
```

The pipe is created before the `fork()`, so that the child inherits it.
That is the only way two processes come to share a pipe: it has no name that a second process could open.

### TODO 2: the child

```C
if (pid == 0) {
	close(fds[0]);
	if (dup2(fds[1], STDOUT_FILENO) < 0) {
		perror("dup2");
		_exit(127);
	}
	close(fds[1]);

	execvp(command[0], command);

	perror(command[0]);
	_exit(127);
}
```

After `dup2()`, the write end has two descriptors in the child, `fds[1]` and 1.
`df` knows about 1 only, so `fds[1]` is closed.

`execvp()` does not return when it works: the process is `df` from then on.
The two lines after it run only when the command could not be started:

```console
./df_pipe dff
```

```text
dff: No such file or directory
the command failed, with exit status 127
```

The child must call `_exit(127)` here.
Without it, a child whose `exec()` failed goes on running the code of the parent: it would close a descriptor, read from the pipe and print a report, and there would be two "parents".
`_exit()` and not `exit()`, so that the buffers of the C library that the child copied from the parent are not written a second time.

### TODO 3: the parent closes the write end

```C
close(fds[1]);
```

This is one line, and it is the one that students most often forget.
Without it the program prints nothing and never ends.

`df` writes its lines and exits, and its descriptors are closed.
The parent reads the lines, and then calls `read()` again, to find the end.
A `read()` on an empty pipe returns 0 only when **no descriptor of the write end is open, in any process**.
The parent still has one, its own `fds[1]`.
The kernel cannot know that the parent will never write to it, so the `read()` waits for data that the parent itself would have to send.

### What the command has open

```console
./df_pipe sleep 30 &
ls -l /proc/$(pgrep -n sleep)/fd
```

```text
lrwx------ 1 student student 64 Dec 14 10:02 0 -> /dev/pts/0
l-wx------ 1 student student 64 Dec 14 10:02 1 -> 'pipe:[2028653]'
lrwx------ 1 student student 64 Dec 14 10:02 2 -> /dev/pts/0
```

`/proc/<pid>/fd` is the descriptor table of a process, one link for each descriptor.
`sleep` has the terminal as 0 and 2, the pipe as 1, and nothing else: no 3 and no 4, because the child closed both.
This listing is the tool for every "why does it hang" in this session.

### The same calls as `popen()`

```console
strace -f -e trace=pipe2,clone,clone3,dup2,execve ./df_pipe
```

```text
pipe2([3, 4], 0)                        = 0
clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|...) = 5031
[pid 5031] dup2(4, 1)                   = 1
[pid 5031] execve("/usr/bin/df", ["df", "-P"], ...) = 0
```

(Shortened: `execvp()` tries each directory of `PATH`, and the failed attempts are left out.)

The same trace for `./df_popen` has the same four calls, with `/bin/sh` in the place of `df`, and then a second process started by the shell.
The C library's `fork()` is the `clone` system call.

## References

* `man 2 pipe`, `man 7 pipe`
* `man 2 dup2`
* `man 3 exec`, `man 2 _exit`
* `man 5 proc`: `/proc/<pid>/fd`
* Lecture 10, parts 04 and 05: the ends of a pipe, and the descriptor table rewired.
