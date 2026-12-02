# Exercise 03: The Last Lines of a File

**Tools:** GCC, Make, tail, cmp, strace

**Directory**: `03-tail/`

## Goal

Print the last lines of a file, like `tail -n`, without reading the rest of it.
Afterwards you will be able to read a file from any position with `lseek()` and `read()`, and to read one backwards.

## Background

The last three lines of a log of forty megabytes are in its last few hundred bytes.
A program that reads the file from the start to find them does ten thousand reads to print three lines.

With system calls, a file is a descriptor, an `int`, and the file pointer is moved with `lseek()`:

```c
off_t lseek(int fd, off_t offset, int whence);
ssize_t read(int fd, void *buf, size_t count);
```

`lseek()` returns the new position, counted from the start of the file.
Asked to go 0 bytes from `SEEK_END`, it returns the size of the file.

`read()` reads at the file pointer and moves it forward by what it read.
There is no call that reads backwards: to look at the block that ends at position `pos`, move the pointer to the start of that block and read forward.

```text
 0                                                   size
 |--------------------------|--------|--------|--------|
                                 3        2        1       the order the blocks are read in
```

The last lines start right after a newline: the third from the end of the file, for the last three lines.
The newline that is the very last byte of the file ends the last line and starts nothing.

## Your Task

Open `tail.c` and complete the five TODOs.

1. **Open** the file, with `open()`.
1. **Write `find_start()`**: the offset at which the last `lines` lines start.
   Size first, then blocks, from the end towards the start, until enough newlines have been seen or the start of the file is reached.
1. **Call it.**
1. **Copy** the file from that offset to its end to the standard output, descriptor `STDOUT_FILENO`.
1. **Close** the file.

## Build & Run

```console
make
seq 1 100 > numbers.txt
./tail 3 numbers.txt
```

## Check Your Work

* The output is that of `tail`, byte for byte: `./tail 3 numbers.txt | cmp - <(tail -n 3 numbers.txt)`.
* It still is when more lines are asked for than the file has, when 0 lines are asked for, for an empty file, and for a file whose last line has no newline at its end.
* It still is when the lines do not fit in a block: make a file with lines of 10,000 characters, and ask for the last two.
* Make a large file (`seq 1 5000000 > big.txt`) and run `strace -e trace=lseek,read,write ./tail 3 big.txt`.
  Every call on the file should be one you can explain, and they should fit on one screen.
* Try `seq 1 10 | ./tail 3 /dev/stdin`.
  Say which call fails, and what `tail` has to do instead for a pipe.
* Bring to the teaching assistant: after `find_start()` returns, where is the file pointer, and why?
