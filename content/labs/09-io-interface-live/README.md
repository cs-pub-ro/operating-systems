# Session 09: The I/O Interface. File I/O

In sessions 06 to 08, the programs used files that were opened and read by code written for you.
This session is about that code: how a program reads and writes a file through a file descriptor, and what the kernel does with each call.

* Reading and writing a file in three ways: through the C library's streams, through system calls, and through a memory mapping.
* The offset of an open file, and how to change it with `lseek()`.
* Common tools written from system calls: `cat`, `xxd`, `tail`, `tr`.
* Writing data from memory to a file, reading it back, and making sure the file on disk is complete.
* Controlling a device that is not a file, the terminal, with `ioctl()`.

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

* Session 03: `malloc()`, `realloc()` and `mmap()`, and the in-memory database you completed there.
* Session 02: what a system call is, and how to trace one with `strace`.
* Lecture 09, for the terms: file descriptor, file descriptor table, the file pointer of an open file.
* A Linux environment with `gcc`, `make`, `strace` and `xxd` installed.

Check that your system has all it needs for the lab, by downloading and running the [`check-prerequisites.sh` script](https://github.com/cs-pub-ro/operating-systems/blob/main/scripts/check-prerequisites.sh):

```console
wget http://raw.githubusercontent.com/cs-pub-ro/operating-systems/refs/heads/main/scripts/check-prerequisites.sh
chmod a+x check-prerequisites.sh
./check-prerequisites.sh
```

The script installs nothing.
It reports what is missing and prints the command that installs it on your distribution.

If something is missing, install and configure it.

## Getting the lab archive

Download [`09-io-interface.zip`](https://github.com/cs-pub-ro/operating-systems/raw/lab-archives/09-io-interface.zip), then unzip it and change into the directory it creates:

```console
wget https://github.com/cs-pub-ro/operating-systems/raw/lab-archives/09-io-interface.zip
unzip 09-io-interface.zip
cd 09-io-interface/
```

Work inside that directory for the rest of the session.

## Task order

The two demos come first, solved together with the teaching assistant.
The core exercises are then solved individually or in teams, in the numeric order shown.
The bonus exercises are optional: start them if you finish the core exercises, or do them at home.

| Order | Task | Type | Objective |
| --- | --- | --- | --- |
| 1 | [`demo-01-cat`](demo-01-cat) | Demo | `cat` with streams, with system calls and with `mmap()`: the same bytes, with very different numbers of system calls. |
| 2 | [`demo-02-seek-cat`](demo-02-seek-cat) | Demo | A `cat` that starts at a given byte: `lseek()`, and the offset that `read()` advances. |
| 3 | [`01-xxd`](01-xxd) | Core | A hex dump in the format of `xxd`: reading exactly 16 bytes, whatever `read()` returns. |
| 4 | [`02-tail`](02-tail) | Core | The last lines of a file, read backwards from its end, and a fallback for a pipe, which has no end to start from. |
| 5 | [`03-persistent-db`](03-persistent-db) | Core | The database of session 03 with a `commit` command: a file format, `fsync()`, and `rename()`. |
| 6 | [`bonus-01-tr`](bonus-01-tr) | Bonus | `tr`: a filter from standard input to standard output, using a table of 256 bytes. |
| 7 | [`bonus-02-noecho`](bonus-02-noecho) | Bonus | A password prompt that turns the terminal's echo off with `ioctl()`, and always turns it back on. |

The first demo does the same work in three ways: through a library that buffers, through system calls, and through memory.
Every task after it uses system calls, and uses `strace` to show which calls reach the kernel.
The second demo adds the offset, which the calls use without taking it as an argument.
`02-tail` uses the offset to read a file backwards, and `03-persistent-db` writes a new file and replaces the old one in one step.

Ask four questions about every program in this session:

* **How many bytes did the call move?**
  `read()` and `write()` can move fewer bytes than requested, and a program that does not check the result is correct only in most cases.
* **Where is the offset now, and which call moved it?**
* **Can this input be seeked?**
  A file can; a pipe and a terminal cannot, and a program that needs to seek must handle them differently.
* **Where are the bytes when the call returns?**
  They can be in a buffer of the C library, in the kernel's page cache, or on the disk, and each of these is a different meaning of "written".

Each exercise directory has a `README.md` with the task.
Where there is also a `FURTHER.md`, it holds optional extensions and questions to work on after the task is done.
