# Exercise 02: The Lines of a File, Last to First

**Tools:** GCC, Make, tac, cmp, strace

**Directory**: `02-tac/`

## Goal

Print the lines of a file in reverse order, like `tac`.

## Background

The last line has to be printed first, so the program cannot print anything until it has reached the end of the file.
The simplest way is to load the whole file into memory.
To do that, the program needs to know the file size before it reads.

Every open file has a **file pointer**: the offset where the next read or write happens.
Reading moves it forward.
`fseek()` moves it to any position, and `ftell()` returns its current position.

```c
int fseek(FILE *stream, long offset, int whence);
long ftell(FILE *stream);
```

`whence` says what `offset` is relative to: `SEEK_SET` (the start of the file), `SEEK_CUR` (the current position) or `SEEK_END` (the end of the file).

In session 03 you set up the buffer for this program, and the code that reads the file and walks the buffer was given to you.
Now you write the whole program.

A line ends with a newline, `'\n'`.
It is not a string, because there is no NUL byte after it.
Print it with `fwrite()`, which takes a length.

## Your Task

Open `tac.c` and complete the five TODOs.

1. **Open** the file.
1. **Find its size**, and move the file pointer back to the start of the file.
1. **Read** the whole file into a buffer of that size.
1. **Walk the buffer backwards**, and write out each line as soon as you find where it starts.
1. **Release** the buffer and the file on every exit path.

## Build & Run

```console
make
seq 1 10 > numbers.txt
./tac numbers.txt
```

## Check Your Work

* The output is identical to that of `tac`, byte for byte: `./tac numbers.txt | cmp - <(tac numbers.txt)`.
* The output still matches for an empty file, a file with one line, a file with empty lines, and a file whose last line does not end with a newline (`printf 'first\nsecond' > no-newline.txt`).
  For the last case, check what `tac` does before you decide that your output is wrong.
* The output also matches for a large file: `seq 1 5000000 > big.txt`.
* Run the program on the large file under `strace -e trace=lseek,read`.
  Count the `read` calls, and find the one that read the file into memory.
* Run it on input that is not a file on disk: `seq 1 10 | ./tac /dev/stdin`.
  The program must fail with an error message instead of printing garbage.
  Find which call fails, and explain what a file has that a pipe does not.
* Discuss with the teaching assistant: the real `tac` works on that pipe.
  What does it do differently?
