# Exercise 01: Copy a File

**Tools:** GCC, Make, cmp, strace

**Directory**: `01-copy-file/`

## Goal

Copy a file, whatever it holds, with `fopen()`, `fread()`, `fwrite()` and `fclose()`.
Afterwards you will be able to write the loop that reads a file to its end, and say how it ends and what can go wrong on the way.

## Background

A `FILE *` is the C library's handle on an open file.
`fopen()` gives one, or `NULL`; the second argument says what the file is opened for, and `"w"` empties a file that exists.

```c
size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream);
```

Both count in items of `size` bytes and return how many **whole items** they handled.
With a `size` of 1 the items are bytes, and the return value is a number of bytes.

`fread()` returns less than it was asked for when the file ends, and also when something fails; `feof()` and `ferror()` say which.
A file is not text: it can hold bytes of any value, a zero included, so nothing that works with strings (`fgets()`, `strlen()`, `fputs()`) can copy one.

The session 03 demo did this copy with you; here the page is blank.

## Your Task

Open `copy.c` and complete the five TODOs.
The variables are yours to declare.

1. **Open the source** for reading.
1. **Open the destination** for writing.
1. **Copy**, a buffer at a time, and count the bytes.
1. **Find out why the loop ended.**
1. **Close** both files.
   The last bytes of the copy may not have left your program before this call: check it.

Every failure gets a message that says what failed, and a program that leaves nothing open.

## Build & Run

```console
make
./copy copy.c copy-of-copy.c
```

## Check Your Work

* The copy is the source, byte for byte.
  `cmp` says so by saying nothing; `ls -l` on the two files is a first look, not a check.
* It works for a file that is not text (`./copy /usr/bin/ls my-ls`), for an empty file, and for a file whose size is not a multiple of the buffer.
* Each of these fails with a message and a non-zero exit status (`echo $?`): a source that does not exist, a destination in a directory that does not exist, and the destination `/dev/full`, a device on which every write fails.
  For the last one, find which of your calls reports the failure, and say why it is that one.
* Run `./my-ls`.
  The bytes are the same as those of `/usr/bin/ls`; find what is not.
* Make a large file (`head -c 16M /dev/urandom > big.bin`) and run the copy under `strace -c`.
  Divide the size of the file by the number of `read` calls.
  Then set `BUFFER_SIZE` to 1, and count again before you guess.
* Bring to the teaching assistant: with a buffer of 1 byte the program makes sixteen million calls to `fread()`; say how many times it enters the kernel, and where the bytes are in between.
