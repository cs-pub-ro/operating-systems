# Exercise 02: See the Output and Keep It

**Tools:** GCC, Make, tee, cmp

**Directory**: `02-tee/`

## Goal

Write `tee`: copy the standard input to the standard output and to a file.
After this exercise you will be able to write a program that works in the middle of a pipeline.

## Background

A build or an installation prints for minutes.
You want to watch the output while it runs, and you want to have it in a file afterwards.
`tee` does both:

```console
make 2>&1 | tee build.log
```

The shell creates the pipe and starts the two programs.
`tee` does not know about the pipe: it reads descriptor 0 and writes descriptor 1, whatever they are connected to.

Two things are different from reading a file.

* `read()` on a pipe returns as soon as there is some data.
  It returns what the other program has written so far, which can be less than you asked for.
  This is good: it is why the output appears while the command runs.
* `write()` can write fewer bytes than you ask for.
  It returns how many bytes it wrote, and you have to write the rest yourself.

`read()` returns 0 when there is no more data.
For a pipe, this happens when the program at the other end has closed it.

## Your Task

Open `tee.c` and complete the four TODOs.

1. **Open** the file for writing.
1. **Write `write_all()`**, which calls `write()` until all the bytes are written.
1. **Copy**: read a block from the standard input, and write it to the standard output and to the file.
1. **Close** the file.

## Build & Run

```console
make
seq 1 10 | ./tee numbers.txt
```

## Check Your Work

* The standard output and the file are both identical to the input.
  Check with a large input: `seq 1 100000 | ./tee out.txt | cmp - <(seq 1 100000)`, then `cmp out.txt <(seq 1 100000)`.
* It also works for a binary input: `./tee copy.bin < /usr/bin/ls | cmp - /usr/bin/ls`.
* Run `(echo one; sleep 2; echo two) | ./tee out.txt`.
  The first line should appear before the second one is written.
* Run `make clean; make 2>&1 | ./tee build.log`, and look at `build.log`.
* Run `yes | ./tee out.txt | head -1`, then `echo "${PIPESTATUS[@]}"`.
  `yes` never stops by itself.
  Find out what stopped `yes` and your program.
* Run `./tee out.txt` with no pipe, type a few lines, and end with Ctrl+D.
  Explain why each line appears twice.
* Discuss with the teaching assistant: your program has no code for pipes.
  Who created the pipes, and who connected them to descriptors 0 and 1?
