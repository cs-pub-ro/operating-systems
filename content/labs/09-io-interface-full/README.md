# Session 09: The I/O Interface. File I/O — Full Contents

This directory holds the complete version of session 09: reference solutions, full explanations, the reference output of every command the tasks ask for, and a test script for every task.

Use it after the live session to review the solutions and the reasoning behind them.
The directory used during the session, with skeletons and task descriptions, is [`09-io-interface-live/`](../09-io-interface-live).

## Learning objectives

By the end of this session you should be able to:

* Open, read, write and close a file with `open()`, `read()`, `write()`, `close()` and with `fopen()`, `fread()`, `fwrite()`, `fclose()`, and explain where each of the two keeps its buffer.
* Map a file into memory with `mmap()`, use the mapping as a buffer, and explain what this saves and what it cannot do.
* Handle a `read()` or a `write()` that moves fewer bytes than requested, and name the kinds of file on which this happens.
* Change the offset of an open file with `lseek()`, use it to find the size of a file, and read a file backwards.
* Tell an input that can be seeked from one that cannot, and handle both.
* Write a structure from memory to a file in a format that can be read back without ambiguity, and replace a file on disk so that it is never partly written.
* Change a terminal setting with `ioctl()`, and restore it on every exit path of the program.

## Prerequisites and required tools

* Session 03: `malloc()`, `realloc()` and `mmap()`, and the in-memory database completed there.
* Session 02: system calls, and `strace`.
* Lecture 09, for the terms: file descriptor, file descriptor table, the file pointer of an open file.
* A Linux environment with `gcc`, `make`, `strace` and `xxd` installed, and Python 3 for the test of the second bonus, which needs a terminal of its own.

## Contents

| Task | Type | Objective |
| --- | --- | --- |
| [`demo-01-cat`](demo-01-cat) | Demo | Streams, system calls and `mmap()` copy the same 79 MB with 38,522, 2,465,282 and 2 calls to `read()` and `write()`. |
| [`demo-02-seek-cat`](demo-02-seek-cat) | Demo | `lseek()` with `SEEK_END`, `SEEK_SET` and `SEEK_CUR`; the offset belongs to the open file, and `read()` advances it. |
| [`01-xxd`](01-xxd) | Core | `read()` returns the bytes that are available: a loop that reads exactly 16 bytes, and output identical to that of `xxd`. |
| [`02-tail`](02-tail) | Core | A backward scan in blocks, the newline at the end of the file, and a fallback for an input that cannot be seeked. |
| [`03-persistent-db`](03-persistent-db) | Core | A length-prefixed binary format, a temporary file, `fsync()`, and `rename()` over the previous commit. |
| [`bonus-01-tr`](bonus-01-tr) | Bonus | A filter: sets expanded from the command line, a table of 256 entries, one lookup per byte. |
| [`bonus-02-noecho`](bonus-02-noecho) | Bonus | `ioctl()` with `TCGETS` and `TCSETS`; terminal settings that remain after the program ends, restored on every exit path and from a signal handler. |

Each task directory contains:

* `README.md` — the tutorial: goal, background, how to build and run, and what the results mean.
* `FURTHER.md` — optional extensions and discussion points, with answers.
* `INSTRUCTOR.md` — notes for whoever runs the session.
* `prompt.txt` — the note the task was written from.
* `test.sh`, run by `make test` — a check of the reference solution against an independent reference: `cat`, `tail`, `xxd`, `tr`, the expected bytes of the format, or a terminal controlled from Python.

## What each task adds

Before this session, every file a program used was opened and read by code written for the students.
In this session the students write that code, and check with `strace` what each call did.

1. **`demo-01-cat`** does the same job in three ways.
   With a 64-byte buffer, the system-call version makes 2.4 million calls and takes 1.9 s.
   The stream version makes 38 thousand calls and takes 0.16 s, because the C library reads 4 KiB at a time, whatever size the program asks for.
   The mapped version makes one `write()`.
   With a 64 KiB buffer, the first two versions take the same time: the stream's buffer helps only when the program's buffer is small.
1. **`demo-02-seek-cat`** shows the offset, the state that the calls use without taking it as an argument, and the call that changes it.
   A program uses `lseek()` to the end to find the size of a file, and to find out that an input, such as a pipe, has no offset.
1. **`01-xxd`** handles short reads: `read(fd, buf, 16)` returns at most 16 bytes, and a pipe returns only the bytes that have arrived.
   Without a loop around `read()`, the program is correct on a file, and prints short lines in the middle of the dump when a pipe delivers the input in parts.
1. **`02-tail`** reads the last block of the file first.
   The last ten lines of a 79 MB file take three reads and 2 ms.
   A pipe has no end to start from, so the program has to read and keep the whole input.
1. **`03-persistent-db`** writes from memory to a file.
   The format stores the length of every name.
   The commit writes a temporary file, calls `fsync()` to move the bytes from the page cache to the disk, and calls `rename()` to replace the previous commit in one step, so the disk never holds a partly written database.
1. **`bonus-01-tr`** is a filter: it takes no file names, reads standard input, writes standard output, and can be used anywhere in a pipeline.
1. **`bonus-02-noecho`** works on a descriptor that is not a file.
   The terminal has settings, `ioctl()` changes them, and they remain after the program ends, so a program that turns echo off must turn it back on on every exit path, including a signal.

Four questions apply to every task: how many bytes did the call move, where is the offset now, can this input be seeked, and where are the bytes when the call returns (in the C library's buffer, in the page cache, or on the disk)?

Pipes, redirection and the descriptors a process inherits are the subject of session 10.
In this session, every descriptor is opened by the program itself, except the three it starts with.
