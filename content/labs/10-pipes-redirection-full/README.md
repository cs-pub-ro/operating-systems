# Session 10: Pipes and Redirection — Full Contents

This directory holds the complete version of session 10: reference solutions, full explanations, the reference output of every command the exercises ask for, and a test script for every task.

Use it after the live session for a full view of the solutions and the reasoning behind them.
The corresponding directory used during the session, with skeletons and task descriptions, is [`10-pipes-redirection-live/`](../10-pipes-redirection-live).

## Learning objectives

By the end of this session you should be able to:

* Run a command from a C program and read its output or write its input, with `popen()` and `pclose()`, and tell whether the command failed.
* Do the same without `popen()`: create a pipe, create a child, connect the pipe to the child's standard input or output with `dup2()`, and run the command with `exec()`.
* Close every pipe end that a process does not use, and explain what happens when one is left open.
* Redirect the standard output and the standard error of a command to a file, and explain why one open file with two descriptors is not the same as the file opened twice.
* Hold a conversation with another program through two pipes, and say where it can block.
* Find out what a process has open by looking at `/proc/<pid>/fd`.
* Say what going through a shell (`sh -c`) adds to running a command, and what it costs.

## Prerequisites and required tools

* Lecture 10, for the vocabulary: pipe, read end and write end, redirection, `dup2()`.
* Session 06: `fork()`, `exec()` and `waitpid()`.
* Session 09: `open()`, `read()`, `write()`, the file pointer, and the buffer of the C library.
* A Linux environment with `gcc`, `make`, `strace`, `bc`, `gzip`, `df`, `cmp`, `tee`, `ps` and `pgrep` installed; `script`, from `util-linux`, for the test of the `nohup` task.

## Contents

| Task | Type | Objective |
| --- | --- | --- |
| [`demo-01-popen-df`](demo-01-popen-df) | Demo | `df -P` run with `popen()` and read like a file; the status of `pclose()` as the only report of a command that failed. |
| [`demo-02-pipe-df`](demo-02-pipe-df) | Demo | The same with `pipe()`, `fork()`, `dup2()` and `execvp()`; the `close()` that the parent must not forget; `/proc/<pid>/fd`. |
| [`01-popen-gzip`](01-popen-gzip) | Core | A log written through `gzip -c > file` with `popen()` in write mode; where the bytes are before `pclose()`; `SIGPIPE`. |
| [`02-tee`](02-tee) | Core | `tee`, with `read()` and `write()`: a read that returns what there is, a write that may be partial, a reader that leaves. |
| [`03-redirect`](03-redirect) | Core | `&>` as a launcher: `open()` and two `dup2()` calls between `fork()` and `exec()`; the exit status passed on; one open file against two. |
| [`04-bc-largest`](04-bc-largest) | Core | A `bc` process driven through two pipes, one formula at a time; the flush, and the pipe end that keeps `bc` from ending. |
| [`bonus-01-nohup`](bonus-01-nohup) | Bonus | `nohup`: `isatty()`, a file opened for appending, `SIGHUP` ignored across `exec()`, and no `fork()`. |
| [`bonus-02-run-command`](bonus-02-run-command) | Bonus | `popen()` without the shell: an argument array, and file names that a command line would take apart. |

Each task directory contains:

* `README.md` — the tutorial: goal, background, how to build and run, and what the results mean.
* `FURTHER.md` — optional extensions and discussion points, with answers (the exercises and the bonuses, not the demos).
* `INSTRUCTOR.md` — notes for whoever runs the session.
* `prompt.txt` — the note the exercise was written from.
* `test.sh`, run by `make test` — a check of the reference solution against an independent reference: `df` and `awk`, `zcat`, `tee`, the shell's own `&>`, `bc` run from the shell, `wc`.

## The through-line of the session

A program reads descriptor 0 and writes descriptors 1 and 2 without knowing what is behind them.
Whoever sets the descriptors up before `exec()` decides: a terminal, a file, a pipe to another program.
Every task of the session sets them up, or is the program they were set up for.

1. **`demo-01-popen-df`** is the convenient way: one call starts a command and gives back a `FILE *` on its output.
   The command can fail without `popen()` failing, and the status from `pclose()` is where the program finds out.
1. **`demo-02-pipe-df`** is the same thing in the four calls it is made of.
   Each process closes the pipe end it does not use, and the one `close()` in the parent decides whether the program ends.
1. **`01-popen-gzip`** turns the pipe around: the program writes and the command reads.
   The data is spread between a buffer, a pipe and another process until `pclose()` returns, and a command that dies takes the writer with it, through `SIGPIPE`.
1. **`02-tee`** is the view from inside: a program that is handed its descriptors by the shell.
   It shows what a pipe does that a file does not, a `read()` that returns early and a writer ended when its reader leaves.
1. **`03-redirect`** rewires descriptors 1 and 2 to a file, between `fork()` and `exec()`.
   Two descriptors of one open file share a file pointer; the same file opened twice has two, and loses half of the output.
1. **`04-bc-largest`** needs both directions, so it needs two pipes, and eight descriptors to account for.
   One missing `fflush()` or one missing `close()` leaves two processes waiting for each other.
1. **`bonus-01-nohup`** is the redirection of exercise 03 made conditional, plus a signal ignored; the launcher does not fork, it becomes the command.
1. **`bonus-02-run-command`** removes the shell that `popen()` puts in the way, and shows what the shell does to a file name with a `;` in it.

Three questions carry the session, and are worth asking of every task: **what do descriptors 0, 1 and 2 of the command lead to at `exec()`**, **which process holds each end of each pipe**, and **how does the program find out that the command failed**.

A pipeline of two commands, `a | b`, is left out on purpose: it is the core of the minishell assignment.
Sockets, which carry data both ways and between machines, are session 11's.
