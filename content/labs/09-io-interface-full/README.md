# Session 09: The I/O Interface. File I/O — Full Contents

This directory holds the complete version of session 09: reference solutions, full explanations, the reference output of every command the exercises ask for, and a test script for every task.

Use it after the live session for a full view of the solutions and the reasoning behind them.
The corresponding directory used during the session, with skeletons and task descriptions, is [`09-io-interface-live/`](../09-io-interface-live).

## Learning objectives

By the end of this session you should be able to:

* Open a file for reading, for writing or for both, with `fopen()` and with `open()`, and say what each mode and each flag does to a file that exists and to one that does not.
* Write the loop that reads a file to its end, with `fread()` and with `read()`, and tell the end of the file from an error.
* Check every call that can fail, and release what is open on every way out of the program.
* Say what the buffer of the C library is, count the system calls a program makes with `strace`, and explain the count.
* Move the file pointer with `fseek()` and `lseek()`, from the start, from the end and from where it is, and use it to find the size of a file and to read a file backwards.
* Map a file with `mmap()`, read and write it as memory, and say what a mapping cannot do that `write()` can.
* Store fixed-size records in a file, and read one back knowing only its number.
* Explain why threads that use one open file have to take turns, even when they only read.

## Prerequisites and required tools

* Lecture 09, for the vocabulary: I/O channel, file descriptor, file descriptor table, file pointer.
* Session 03: buffers, `malloc()`, `mmap()` for anonymous memory, and the labels at the end of `main()` that release things in order.
* Session 07, for the last exercise: the in-memory database with a mutex in it.
* A Linux environment with `gcc`, `make`, `strace`, `xxd`, `cmp`, `diff`, `od`, `stat`, `tac`, `tail` and `tr` installed; `script`, from `util-linux`, for the test of the password task.

## Contents

| Task | Type | Objective |
| --- | --- | --- |
| [`demo-01-xxd`](demo-01-xxd) | Demo | One hex dump, written three times: with the C library, with system calls, and with the files mapped in memory; the system calls of each, counted. |
| [`demo-02-xxd-range`](demo-02-xxd-range) | Demo | A hex dump of a part of a file: `fseek()` from the start and from the end, `ftell()`, and the `lseek()` they turn into. |
| [`01-copy-file`](01-copy-file) | Core | A copy with `fopen()`, `fread()`, `fwrite()` and `fclose()`: the loop, the short last block, and an error that only `fclose()` reports. |
| [`02-tac`](02-tac) | Core | The lines of a file last to first: the size by `fseek()` and `ftell()`, one `fread()`, a walk backwards through memory. |
| [`03-tail`](03-tail) | Core | The last lines of a file with `lseek()` and `read()`, block by block from the end, without touching the rest. |
| [`04-persistent-db`](04-persistent-db) | Core | The database of session 07 with its records in a file: a record's place computed from its number, and a file pointer that needs the lock. |
| [`bonus-01-tr`](bonus-01-tr) | Bonus | One character replaced with another, file to file, with `open()`, `read()` and `write()`: flags, the mode, the partial write. |
| [`bonus-02-tr-in-place`](bonus-02-tr-in-place) | Bonus | The same when input and output are one file: two names for one inode, and one descriptor read and written. |
| [`bonus-03-ls`](bonus-03-ls) | Bonus | A directory listed with `opendir()` and `readdir()`, and each entry described with `lstat()`. |
| [`bonus-04-password`](bonus-04-password) | Bonus | A password read with the echo of the terminal off: `tcgetattr()` and `tcsetattr()`, which are `ioctl()`. |

Each task directory contains:

* `README.md` — the tutorial: goal, background, how to build and run, and what the results mean.
* `FURTHER.md` — optional extensions and discussion points, with answers (the exercises and the bonuses, not the demos).
* `INSTRUCTOR.md` — notes for whoever runs the session.
* `prompt.txt` — the note the exercise was written from.
* `test.sh`, run by `make test` — a check of the reference solution against an independent reference: `xxd`, `cmp`, `tac`, `tail`, `tr`, `stat`, or the records read back with `od`.

## The through-line of the session

Until now the programs of these sessions had their I/O written for them.
In this session it is the exercise, and it is done three ways: through the C library, through system calls, and through a mapping.
The tasks are small versions of tools that every system has, so each has a reference to compare with, byte for byte.

1. **`demo-01-xxd`** is the same program three times.
   The outputs are identical, and the system calls are not: a few thousand with the C library's buffer, two million with a `read()` and a `write()` for every sixteen bytes, and almost none with the two files mapped.
   A `FILE` is a descriptor and a buffer; a mapping is a file with no calls in the loop, and with a size that has to be known first.
1. **`demo-02-xxd-range`** adds the file pointer as something the program sets.
   Dumping the last hundred bytes of a large file reads the last block of it and nothing else.
1. **`01-copy-file`** is the loop of the first demo, written alone.
   What there is to learn is at its edges: the last block that is shorter than the buffer, the end of the file against an error, and the data still in the buffer when `fclose()` is called.
1. **`02-tac`** uses the pointer to ask for the size of a file, then holds the whole file in memory.
   It is the simple way, and it costs as much memory as the file is large.
1. **`03-tail`** is the other way: system calls, a block at a time from the end, and a number of calls that depends on the lines asked for and not on the size of the file.
1. **`04-persistent-db`** puts a data structure in a file.
   Fixed-size records make the file an array, `lseek()` is the index, and what was written is there at the next run.
   The file pointer is shared by every thread that uses the descriptor, so a function that only reads still changes shared state, and still needs the lock that session 07 gave it for another reason.
1. **`bonus-01-tr`** is the copy again with system calls, where a `write()` may take less than it was given.
1. **`bonus-02-tr-in-place`** asks what "the same file" means, and answers with the inode; then reads and writes through one descriptor.
1. **`bonus-03-ls`** reads what the kernel keeps about a file besides its content.
1. **`bonus-04-password`** uses the operation that is neither reading nor writing: control, on a terminal.

Three questions carry the session, and are worth asking of every task: **how many system calls does it make**, **where is the file pointer now, and who else moves it**, and **what happens when this call fails**.

Everything here is a file on disk, or a terminal.
Pipes and redirection are session 10's.
