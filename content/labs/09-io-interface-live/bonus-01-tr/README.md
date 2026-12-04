# Bonus 01: Replace a Character

**Tools:** GCC, Make, tr, cmp

**Directory**: `bonus-01-tr/`

## Goal

Copy one file to another and replace every occurrence of one character with another, like `tr`, using only system calls.
After this exercise you will be able to write the read-and-write loop with `read()` and `write()`, including the case where `write()` writes fewer bytes than requested.

## Background

`tr a b` reads from its standard input and writes to its standard output.
This program takes the two files as arguments instead: `./tr <from> <to> <input> <output>`.

```c
int open(const char *pathname, int flags, mode_t mode);
ssize_t read(int fd, void *buf, size_t count);
ssize_t write(int fd, const void *buf, size_t count);
```

`open()` uses flags for what the mode string of `fopen()` specified: `O_RDONLY`, or `O_WRONLY` together with `O_CREAT` and `O_TRUNC`.
The third argument sets the permissions.
`open()` uses it only when it creates the file, and in that case you must pass it.

`read()` returns the number of bytes it read: 0 at the end of the file, and -1 on error.
`write()` returns the number of bytes it wrote, which **may be less** than `count`.
On a pipe, a socket, a terminal or a full disk, it writes as much as it can and returns that number.
The caller has to write the remaining bytes.

## Your Task

Open `tr.c` and complete the four TODOs.

1. **Open** the input and the output.
1. **The loop**: read a block, replace every `from` in it with `to`, and write the block.
1. **`write_all()`**: keep calling `write()` until every byte of the block is written.
1. **Close** both files.

## Build & Run

```console
make
printf 'banana bandana\n' > input.txt
./tr a o input.txt output.txt
cat output.txt
```

## Check Your Work

* The output file is identical to the output of `tr`: `tr a o < input.txt | cmp - output.txt`.
* It also matches for a binary file, and for a file a few megabytes long: `head -c 4M /dev/urandom > big.bin`.
* If the output file already existed and was longer than the new output, it now holds only the new output, with nothing after it.
* Pass the permissions `0666` to `open()`, delete the output file, run the program and look at the new file with `ls -l`.
  The permissions differ from the ones you asked for; the `umask` command shows why.
* Make a copy of `input.txt` and run `./tr a o copy.txt copy.txt`, with the same file as input and output.
  Look at the file afterwards, and use your own code to work out which call caused the result.
  The next task deals with this case.
