# Exercise 02: The Lines of a File, Last to First

**Tools:** GCC, Make, tac, cmp, strace

**Directory**: `02-tac/`

## Goal

Print the lines of a file in reverse order, like `tac`.
Afterwards you will be able to find the size of a file by moving its file pointer, read a whole file into memory, and say which inputs this cannot be done to.

## Background

The last line has to come out first, so nothing can be printed until the end of the file has been seen.
The simple way is to have the whole file in memory, and for that the program needs its size before it reads a byte.

Every open file has a **file pointer**: the offset at which the next read or write happens.
Reading moves it forward; `fseek()` puts it anywhere, and `ftell()` says where it is.

```c
int fseek(FILE *stream, long offset, int whence);
long ftell(FILE *stream);
```

`whence` says what `offset` is counted from: `SEEK_SET`, the start of the file, `SEEK_CUR`, where the pointer is now, or `SEEK_END`, the end of the file.

In session 03 you gave this program its buffer, and the reading and the walk were written for you.
Now the whole of it is yours.

A line ends in a newline, `'\n'`, and is not a string: there is no NUL after it.
Print it with `fwrite()`, which takes a length.

## Your Task

Open `tac.c` and complete the five TODOs.

1. **Open** the file.
1. **Find its size**, and put the file pointer back where reading starts.
1. **Read** all of it into a buffer of that size.
1. **Walk the buffer backwards**, and write each line as you find where it starts.
1. **Release** the buffer and the file, on every way out.

## Build & Run

```console
make
seq 1 10 > numbers.txt
./tac numbers.txt
```

## Check Your Work

* The output is that of `tac`, byte for byte: `./tac numbers.txt | cmp - <(tac numbers.txt)`.
* It still is for an empty file, a file of one line, a file with empty lines in it, and a file whose last line has no newline at its end (`printf 'first\nsecond' > no-newline.txt`).
  Look at what `tac` does with the last of these before deciding that your output is wrong.
* It still is for a large file: `seq 1 5000000 > big.txt`.
* Run it on the large file under `strace -e trace=lseek,read`.
  Count the `read` calls, and find the one that brought the file in.
* Give it something that is not a file on a disk: `seq 1 10 | ./tac /dev/stdin`.
  The program must fail with a message, not print nonsense.
  Find which call fails, and say what a pipe does not have that a file has.
* Bring to the teaching assistant: `tac` itself works on that pipe.
  What must it be doing differently?
