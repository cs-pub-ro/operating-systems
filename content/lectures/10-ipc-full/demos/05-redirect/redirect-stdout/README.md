# Demo: Redirecting the Standard Output

Two programs that send what is written to descriptor 1 into a file: one does it to itself, the other to a child, before the child runs `ls`.

## Goal

See that redirection is a change to the file descriptor table, made with `dup2()`, and that a shell makes it in the child, between `fork()` and `exec()`, so that the program it runs needs no change.

## Background

`printf()`, `puts()` and the rest of the C library's output end in `write(1, ...)`.
The 1 is fixed; where entry 1 of the table leads is not.

`dup2(oldfd, newfd)` makes entry `newfd` point to the channel that entry `oldfd` points to, closing `newfd` first if it was open.
After it, both entries lead to one channel.

Two properties of the table, from lecture 09 and lecture 06, turn that into a tool.

* `fork()` gives the child a copy of the table.
* `exec()` replaces the program and keeps the table.

| Program | What it does |
| --- | --- |
| `redirect_stdout` | opens `out.txt`, points its own entry 1 at it, and calls `puts()` |
| `redirect_child_stdout` | opens `out.txt`, creates a child, points the child's entry 1 at it, and runs `ls` in the child: what a shell does for `ls > out.txt` |

Both report their steps on the standard error or from the parent, which are not redirected, so the report appears on the terminal.

## Build and run

```console
make
./redirect_stdout
cat out.txt
./redirect_child_stdout
cat out.txt
```

## Results and explanations

### In the process itself

```text
$ ./redirect_stdout
open("out.txt", O_WRONLY | O_CREAT | O_TRUNC) = 3
dup2(3, 1) = 1
close(3) = 0
puts("Hello, World!") done
$ cat out.txt
Hello, World!
```

`puts()` printed nothing on the terminal, and the line is in the file.

`strace` shows that the C library did what it always does:

```text
$ strace -o trace.txt -e trace=openat,dup2,close,write ./redirect_stdout
[...]
$ grep -v 'write(2' trace.txt
[...]
openat(AT_FDCWD, "out.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 3
dup2(3, 1)                              = 1
close(3)                                = 0
write(1, "Hello, World!\n", 14)         = 14
+++ exited with 0 +++
```

`write(1, ...)`, as in any other program.
The call is the same; entry 1 is not.

Three calls, each with a reason.

1. `open()` makes a channel to the file. It gets entry 3, the lowest free one.
1. `dup2(3, 1)` makes entry 1 point to that channel. The channel to the terminal that entry 1 had loses a reference, and lives on through entries 0 and 2.
1. `close(3)` removes an entry nobody needs. The channel to the file lives on through entry 1.

The `write()` comes last in the trace, after the report of `puts()`, although `puts()` was called before.
Descriptor 1 leads to a file now, and the C library buffers output to a file until the buffer is full or the program ends: the buffering of lecture 02, which also depends on what is at the other end.

### In a child, for another program

```text
$ ./redirect_child_stdout
[parent 779649] open("out.txt") = 3
[child  779650] dup2(3, 1), close(3), exec ls
[parent 779649] the child ended; this line is on the terminal
$ cat out.txt
Makefile
out.txt
README.md
redirect_child_stdout
redirect_child_stdout.c
redirect_child_stdout.o
redirect_stdout
redirect_stdout.c
redirect_stdout.o
```

`ls` is the system's `ls`.
It writes its listing to descriptor 1 and knows nothing about `out.txt`.

The `dup2()` is done by the child, in the few lines between `fork()` and `exec()`.
At that point the process is the new one, so the change does not touch the parent, and the code is still ours, so we can make it.
After `exec()` the code is `ls`, and the table is as we left it.

The parent's last line appears on the terminal.
Its entry 1 was never changed: the two processes have a table each, since `fork()`.

A shell does the same for every redirection it is asked for.

| Shell | In the child, before `exec()` |
| --- | --- |
| `cmd > file` | `open(file, O_WRONLY \| O_CREAT \| O_TRUNC)`, `dup2(fd, 1)`, `close(fd)` |
| `cmd >> file` | the same with `O_APPEND` in place of `O_TRUNC` |
| `cmd < file` | `open(file, O_RDONLY)`, `dup2(fd, 0)`, `close(fd)` |
| `cmd 2> file` | as for `>`, with `dup2(fd, 2)` |
| `cmd 2>&1` | `dup2(1, 2)` |

## Going further

* `out.txt` is in the listing that `ls` wrote into `out.txt`.
  At which of the three steps did the file come to exist?
* Replace `dup2(fd, 1)` and `close(fd)` in `redirect_stdout.c` with `close(1)` followed by the `open()`.
  Why does this work, and which rule of lecture 09 does it rest on? What could go wrong in a program with several threads?
* Make `redirect_child_stdout` do `ls > out.txt 2>&1`, and then `ls 2>&1 > out.txt`, with `ls` given a file that does not exist.
  Why do the two differ?
* In `redirect_stdout.c`, call `puts()` once before the `dup2()` as well, and run the program with its output on the terminal and then as `./redirect_stdout | cat`.
  Where does each line go in each case? Lecture 02 has the explanation.
* Check with the shell: `strace -f -e trace=openat,dup2,execve -o trace.txt bash -c 'ls > out.txt'`.

## References

* `man 2 dup`, for `dup2()` and `dup3()`
* `man 2 execve`, on what is kept across an `exec()`; `man 2 fcntl`, under `FD_CLOEXEC`, for what is not
* `man 1 bash`, under *Redirection*
* Kerrisk, *The Linux Programming Interface*, section 5.5, *Duplicating file descriptors*
