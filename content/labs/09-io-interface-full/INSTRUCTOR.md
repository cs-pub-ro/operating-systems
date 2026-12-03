# Instructor Notes: Session 09 — The I/O Interface. File I/O

Notes for preparing and running the session.
Per-task notes are in `INSTRUCTOR.md` inside each task directory.

## Shape of the session

Two demos, three core exercises, two bonuses.
The first demo copies the same file through a stream, through system calls and through a mapping, and counts the calls with `strace -c`; the later tasks use the same calls.
The second demo adds the offset.
`02-tail` changes the offset, `01-xxd` relies on consecutive reads advancing it, and `03-persistent-db` writes a file from offset 0.

The two demos together should take a little under half of the session.
The first has three programs and the measurements; if time is short, shorten the second, not the first.

## Order of the tasks

1. **`demo-01-cat`** — streams, system calls, mapping; the owner of the buffer decides the number of calls; `read()` and `write()` return the number of bytes they moved.
1. **`demo-02-seek-cat`** — `lseek()` with the three whences; the size; seeking past the end is allowed, a pipe has no offset; the offset belongs to the open file.
1. **`01-xxd`** — short reads: a loop for a record of fixed size, which only a pipe shows to be necessary.
1. **`02-tail`** — reading backwards; the cost depends on the output, not on the input; a fallback for an input that cannot be seeked.
1. **`03-persistent-db`** — from memory to a file: a format, `fsync()`, and a `rename()` that replaces the previous commit in one step.
1. **`bonus-01-tr`** — a filter: the loop of the first demo on standard input, with a table lookup for each byte.
1. **`bonus-02-noecho`** — a device that is not a file; settings that remain after the program ends; restoring them on every exit path, including a signal.

Four questions apply to every program, and the live README lists them at its end: how many bytes did the call move, where is the offset now, can this input be seeked, and where are the bytes when the call returns.

## System calls, checked with `strace`

From `demo-01-cat` on, every task uses `open()`, `read()`, `write()`, `lseek()` and `close()`, and every task has a `Check Your Work` item that uses `strace`.
Session 02 introduced `strace`; this session uses it in every task.
Use `strace -c` to count calls, `strace -e trace=...` to read them in order, and `-o file` whenever the program prints a lot.

Streams appear in `demo-01-cat`, for comparison, and in the `FURTHER.md` items where they are the better tool.
A student who writes `01-xxd` with `fread()` has a correct and faster program, but has not done the exercise; the README asks for `read()`.

## Pipes and redirection are session 10

In this session, pipes appear only as inputs that cannot be seeked, and `<` only as a way to give a program a file on descriptor 0.
`dup()`, `pipe()`, and the descriptors a child inherits belong to the next session.
The full README of `demo-02-seek-cat` shows a shared offset with the shell's `read` builtin and `cat` reading the same descriptor 0, which needs no extra program; lecture 09 has the comparison of `open()`, `dup()` and `fork()`.

## The mistakes the session is built around

* **`write(fd, buf, sizeof(buf))` instead of `n`** (`demo-01-cat`) — extra bytes at the end of the copy.
* **`fread()` with the size and the count swapped** — one byte per block, and the last part of the file lost.
* **`if (map == NULL)`** — `mmap()` returns `MAP_FAILED` on failure.
* **A single `read()` for a 16-byte line** (`01-xxd`) — correct on every file, short lines from a pipe.
* **A signed `char` buffer** — `ffffffe2` in the dump, negative indices in the table of `tr`.
* **The final newline counted as a line** (`02-tail`) — N - 1 lines printed.
* **`size_t i` in a backward loop** — `-Wextra` warns, and the loop does not end.
* **A `size_t` written into a 4-byte field** (`03-persistent-db`) — a header 4 bytes too long, which the loader refuses.
* **Overwriting `db.bin` in place, or renaming before `fsync()`** — passes every test except the one on the order of the calls.
* **The change made on the saved settings** (`bonus-02-noecho`) — the restore then writes back echo off.

## Timing and pacing

The three core exercises fit in a session for a group that completed the demos with the teaching assistant.
`01-xxd` is short once `read_full()` is understood; most of its time goes into the format of the last line.
`02-tail` takes the longest, and groups often have off-by-one errors in it; point them to the small files of `Check Your Work` rather than to the code.
`03-persistent-db` has two functions, and the discussion of the order of the calls in a commit is more useful than the code; if the session runs late, discuss it and let students finish the code at home.
Nearly all students do the bonuses at home.

If the demos took too long, shorten the second one: the size, the seek, the `strace` of one run, the pipe.
Keep the shell example of the shared offset, which takes thirty seconds.

## Measurements need a file in the page cache

Every time in the notes was measured with the file in the page cache.
`big.txt` is in the page cache right after it is created; after a reboot, or on a VM with little memory, the first run reads it from the disk and is slower.
Run every command twice before quoting a number.
With the output sent to `/dev/null`, `cat_mmap` appears to take no time, because nothing reads the mapped pages; time it with the output sent to a file.

## Demonstrations to run

* **`strace -c` of the three versions of `cat` on `big.txt`, with `BUF_SIZE` 64, then 65536.**
  Write the three counts on the board, 1.2 million, 19 thousand and one, then show that two of them become equal with the larger buffer.
* **`strace -e trace=lseek,read ./seek_cat hello.txt 7`.**
  The two reads take no position, and the offset is 14 at the end.
* **`(printf abc; sleep 1; printf def) | ./my_xxd`** with a version that uses a single `read()`.
  It prints two short lines, which shows a short read directly.
* **`strace -e trace=openat,lseek,read ./my_tail big.txt`, then the same on a file ten times larger.**
  Both runs make three reads.
* **`strace -e trace=openat,write,fsync,close,rename ./db < input.txt`**, followed by the question of what is on the disk between each two calls.

## Verified reference values

Measured on Ubuntu 24.04, gcc 13.3, glibc 2.39, GNU coreutils 9.4, xxd 2023-10-25, kernel 7.0, x86-64, an Intel Core Ultra 7 165H with 22 logical CPUs, ext4 on NVMe; every file in the page cache.

| Fact | Value |
| --- | --- |
| `seq 1 10000000 > big.txt` | 78,888,897 bytes |
| `cat_syscall`, `cat_stdio`, `cat_mmap`, 64-byte buffer | 1,232,642 / 19,262 / 1 reads; 1.86 / 0.16 / 0.06 to 0.11 s |
| The same with a 64 KiB buffer | `cat_syscall` 1,206 reads, 0.08 s; `cat_stdio` 1,207 reads, 0.09 s |
| `./seek_cat hello.txt 7` | `world!`; the offset goes from 7 to 14 |
| A pipe given to `seek_cat` | `Illegal seek` |
| `my_xxd` / `xxd` on `big.txt` | 8.2 s, 4,930,560 reads / 1.24 s |
| `my_tail big.txt` | three reads, no measurable time; through a pipe 0.13 s and 78 MB |
| `db.bin` for `input.txt` | 50 bytes; a commit is 12 writes, `fsync`, `close`, `rename` |
| `fsync()` of a small file | 0.7 to 1.1 ms |
| `my_tr a-z A-Z`, 100 MB | 0.17 s, 0.08 s with `-O2`; `tr` 0.08 s |
| `noecho` with input from a pipe | `TCGETS` fails with `ENOTTY`; the passwords are read anyway |

The task notes have the other values.
The absolute times differ between machines; the ratios between them should not.

## Practical notes

* **Disk and memory.**
  `big.txt` is 79 MB in `demo-01-cat` and about 7 MB in `02-tail`, where the README creates it with `seq 1 1000000`; `make clean` removes the first one.
  `cat_mmap` maps the whole file, which takes 78 MB of memory for `big.txt`.
* **`/usr/bin/time` is the program**, used in `demo-01-cat` for page faults and memory; the shell keyword `time` is enough everywhere else.
* **Skeletons.**
  Every skeleton builds, with warnings about unused variables and functions, and runs; the task notes say what each prints before its TODOs are done.
  The skeleton of `01-xxd` has `read_full()` as a single `read()` on purpose, and the skeleton of `02-tail` already handles pipes, through the given `tail_stream()`.
* **Every full task has `make test`.**
  The live directories have no test scripts, on purpose: the checks the READMEs ask for are `diff` against `xxd`, `cmp` against `tail` and `tr`, and `strace`.
  The test of `bonus-02-noecho` needs `python3`, to create a terminal.
* **A read-only directory.**
  `03-persistent-db` asks students to run `chmod a-w .`; `make` fails in that directory until `chmod u+w .`.
* **A terminal with echo off.**
  `bonus-02-noecho` can leave a terminal with echo off; typing `stty sane` and Enter fixes it, even though the command is not shown.
  An interactive `bash` restores the terminal settings after a program killed by a signal, which is why that task runs its signal checks through `bash -c`.
* `check-prerequisites.sh` checks for `strace`, `xxd` and `/usr/bin/time` for this session.
