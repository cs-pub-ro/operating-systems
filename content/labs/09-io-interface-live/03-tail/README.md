# Exercise 03: The Last Lines of a File

**Tools:** GCC, Make, tail, cmp, strace

**Directory**: `03-tail/`

## Goal

Print the last lines of a file, like `tail -n`, without reading the rest of it.
After this exercise you will be able to read a file from any position with `lseek()` and `read()`, and to read a file backwards.

## Background

In a log file of forty megabytes, the last three lines are in the last few hundred bytes.
A program that reads the file from the start to find them makes ten thousand reads to print three lines.

At the system call level, an open file is a descriptor (an `int`), and you move the file pointer with `lseek()`:

```c
off_t lseek(int fd, off_t offset, int whence);
ssize_t read(int fd, void *buf, size_t count);
```

`lseek()` returns the new position, counted from the start of the file.
If you ask it to move 0 bytes from `SEEK_END`, it returns the size of the file.

`read()` reads from the file pointer and moves it forward by the number of bytes it read.
No call reads backwards.
To read the block that ends at position `pos`, move the pointer to the start of that block and read forward.

```text
 0                                                   size
 |--------------------------|--------|--------|--------|
                                 3        2        1       the order the blocks are read in
```

The last lines start right after a newline.
For the last three lines, that is the third newline from the end of the file.
If the last byte of the file is a newline, it ends the last line and does not start a new one.

## Your Task

Open `tail.c` and complete the five TODOs.

1. **Open** the file with `open()`.
1. **Write `find_start()`**, which returns the offset where the last `lines` lines start.
   Get the size first, then read blocks from the end towards the start, until you have seen enough newlines or reached the start of the file.
1. **Call it.**
1. **Copy** the file from that offset to the end to the standard output (descriptor `STDOUT_FILENO`).
1. **Close** the file.

## Build & Run

```console
make
seq 1 100 > numbers.txt
./tail 3 numbers.txt
```

## Check Your Work

* The output is identical to that of `tail`, byte for byte: `./tail 3 numbers.txt | cmp - <(tail -n 3 numbers.txt)`.
* The output still matches when you ask for more lines than the file has, when you ask for 0 lines, for an empty file, and for a file whose last line does not end with a newline.
* The output still matches when the lines are longer than a block: make a file with lines of 10,000 characters, and ask for the last two.
* Make a large file (`seq 1 5000000 > big.txt`) and run `strace -e trace=lseek,read,write ./tail 3 big.txt`.
  You should be able to explain every call on the file, and all of them should fit on one screen.
* Try `seq 1 10 | ./tail 3 /dev/stdin`.
  Find which call fails, and explain what `tail` has to do differently for a pipe.
* Discuss with the teaching assistant: after `find_start()` returns, where is the file pointer, and why?
