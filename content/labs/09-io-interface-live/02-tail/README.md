# Exercise 02: The Last Lines of a File

**Tools:** GCC, Make, strace

**Directory**: `02-tail/`

## Goal

Write `my_tail`, which prints the last lines of a file as `tail -n` does, by reading the file backwards from its end.
You will learn to use `lseek()` to read a file in any order, and what a program can do with an input that has no offset.

## Background

A simple `tail` reads the whole file and keeps the last lines it has seen.
To print the last 10 lines of a log of several gigabytes, it reads several gigabytes to print a few hundred bytes.

A file on disk can be read in any order.
`lseek(fd, 0, SEEK_END)` moves the offset to the end of the file and returns it, which is the size of the file.
The program can then read the last block of the file, then the block before it, count the newlines from the end, and stop when it has found enough.
The cost then depends on the length of the lines printed, not on the size of the file.

Two details decide where the count stops:

* The newline at the end of the file ends the last line; it does not start a new one.
  `one\ntwo\n` has two lines, and the last one is `two\n`.
* A file can end without a newline, as in `one\ntwo`; its last line is then `two`.

A pipe cannot be read this way: `lseek()` on a pipe fails with `ESPIPE`, because the bytes already read are gone and the bytes still to come do not exist yet.
`my_tail.c` checks for this and, for a pipe, calls `tail_stream()`, which is already written: it reads the whole input into memory and looks for the lines there.
The parsing of `-n`, the opening of the file and the copy helpers are also written.

## Your Task

Open `my_tail.c` and complete the two TODOs.

1. **`find_start()`** — read the file backwards, block by block, and return the offset at which the last `lines` lines start.
1. **`tail_seekable()`** — print the file from that offset to its end.

## Build & Run

```console
make
seq 1 1000000 > big.txt
./my_tail big.txt
./my_tail -n 3 big.txt
```

## Check Your Work

* Compare the output with `tail -n N` on the same file, for several values of N, using `cmp` or `diff` rather than reading the outputs.
* Small files are where a backward scan most often fails: an empty file, a file of three empty lines (`printf '\n\n\n'`), a file whose last line has no newline, a file with fewer lines than requested, and `-n 0`.
  Create each of them and compare again.
* Create a file whose lines are longer than a block, and one with a newline exactly at byte 4095 or 4096, and compare.
* Run `strace -e trace=lseek,read ./my_tail big.txt` and count the reads from the file.
  Then run it on a file ten times larger, and describe what changed.
* Run it on standard input in three ways: `./my_tail < big.txt`, `cat big.txt | ./my_tail`, and `./my_tail` with input typed at the terminal and ended with Ctrl-D.
  Use `strace` to find out which of them can be seeked and which fall back to reading everything, and explain why `< big.txt` is not a pipe.
