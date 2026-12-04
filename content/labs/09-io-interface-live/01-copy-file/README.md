# Exercise 01: Copy a File

**Tools:** GCC, Make, cmp, strace

**Directory**: `01-copy-file/`

## Goal

Copy a file with `fopen()`, `fread()`, `fwrite()` and `fclose()`.

## Background

A `FILE *` is the C library's handle for an open file.
`fopen()` returns one, or `NULL` if it fails.
The second argument says what the file is opened for, and `"w"` empties the file if it already exists.

```c
size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream);
```

Both functions work in items of `size` bytes and return the number of **complete items** they read or wrote.
With a `size` of 1, each item is one byte, so the return value is a number of bytes.

`fread()` returns fewer items than requested when it reaches the end of the file, and also when an error occurs.
Use `feof()` and `ferror()` to find out which of the two happened.
A file is not necessarily text.
It can contain bytes of any value, including zero, so you cannot copy it with string functions such as `fgets()`, `strlen()` or `fputs()`.

## Your Task

Open `copy.c` and complete the five TODOs.

1. **Open the source** for reading.
1. **Open the destination** for writing.
1. **Copy** the file one buffer at a time, and count the bytes.
1. **Find out why the loop ended.**
1. **Close** both files.
   The last bytes of the copy may not leave your program until this call, so check its return value.

## Build & Run

```console
make
./copy copy.c copy-of-copy.c
```

## Check Your Work

* The copy is identical to the source, byte for byte.
  `cmp` prints nothing when the two files are identical.
  Looking at the two files with `ls -l` is a quick first look, but it does not prove they are identical.
* It works for a binary file (`./copy /usr/bin/ls my-ls`), for an empty file, and for a file whose size is not a multiple of the buffer size.
* The program prints an error message and exits with a non-zero status (check with `echo $?`) in each of these cases: the source does not exist, the destination is in a directory that does not exist, or the destination is `/dev/full`, a device on which every write fails.
  For `/dev/full`, find which of your calls reports the failure, and explain why it is that call.
* Run `./my-ls`.
  It has the same bytes as `/usr/bin/ls`; find out what is different.
* Make a large file (`head -c 16M /dev/urandom > big.bin`) and run the copy under `strace -c`.
  Divide the file size by the number of `read` calls.
  Then set `BUFFER_SIZE` to 1 and count the calls again instead of guessing.
* Discuss with the teaching assistant: with a 1-byte buffer, the program calls `fread()` sixteen million times.
  How many times does it enter the kernel, and where are the bytes in the meantime?
