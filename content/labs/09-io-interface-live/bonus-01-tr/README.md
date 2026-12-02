# Bonus 01: Replace a Character

**Tools:** GCC, Make, tr, cmp

**Directory**: `bonus-01-tr/`

## Goal

Copy a file to another, replacing every occurrence of one character with another, like `tr`, with system calls only.
Afterwards you will be able to write the read-and-write loop with `read()` and `write()`, including the case where `write()` does less than it was asked.

## Background

`tr a b` reads its standard input and writes its standard output.
This program takes the two files as arguments instead: `./tr <from> <to> <input> <output>`.

```c
int open(const char *pathname, int flags, mode_t mode);
ssize_t read(int fd, void *buf, size_t count);
ssize_t write(int fd, const void *buf, size_t count);
```

`open()` needs flags that say what `fopen()`'s mode said: `O_RDONLY`, or `O_WRONLY` together with `O_CREAT` and `O_TRUNC`.
The third argument, the permissions, is read only when the file is created, and has to be there then.

`read()` returns the number of bytes it read: 0 at the end of the file, -1 on an error.
`write()` returns the number of bytes it wrote, which **may be less** than `count`: on a pipe, a socket, a terminal or a full disk, it takes what it can and says how much that was.
The rest is the caller's to send again.

## Your Task

Open `tr.c` and complete the four TODOs.

1. **Open** the input and the output.
1. **The loop**: a block in, every `from` in it made a `to`, the block out.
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

* The output file is what `tr` gives: `tr a o < input.txt | cmp - output.txt`.
* It still is for a file that is not text, and for one a few megabytes long: `head -c 4M /dev/urandom > big.bin`.
* An output file that existed, and was longer than the new output, holds the new output and nothing after it.
* Give `open()` the permissions `0666`, delete the output file, run the program and look at the new file with `ls -l`.
  The permissions are not the ones you asked for; the command `umask` prints the reason.
* Make a copy of `input.txt` and run `./tr a o copy.txt copy.txt`, the same file as input and as output.
  Look at the file afterwards, and work out from your own code which call did that.
  That is the next task.
