# Instructor Notes: Copy a File

## Purpose

The loop of the first demo, written alone, with nothing to format in between.
It is deliberately small: the session's first exercise should be finished by everybody, and what there is to learn in it is in the five checks, not in the loop.
The session 03 demo copied a file with the same four functions, with the I/O given; some students will remember, and that is fine.

## Expected answers

* **TODO 1, 2**: `fopen()` with `"rb"` and `"wb"`, each checked, the second failure closing the first file.
* **TODO 3**: `while ((n = fread(buffer, 1, BUFFER_SIZE, src)) > 0)`, `fwrite()` of `n` bytes, compared with `n`.
* **TODO 4**: `ferror(src)`.
* **TODO 5**: `fclose(dst)` checked against `EOF`, then `fclose(src)`.

Variables: a buffer, two `FILE *`, a `size_t`.
A local array of 4,096 bytes is fine; so is `malloc()`, with one more label.

## Things students get wrong

* **`fwrite(buffer, 1, BUFFER_SIZE, dst)`**: every copy is a multiple of 4,096 bytes.
  `cmp` says `EOF on copy.c`; `ls -l` shows it at once.
* **Size and count swapped in `fread()`**: the last block is lost, and a file smaller than the buffer is copied as an empty file.
* **`while (!feof(src))`**: correct output by luck, one useless iteration, and an endless loop on a read error.
  Ask what `feof()` returns before the first read.
* **`fgets()` and `fputs()`**: works on `copy.c`, fails on `/usr/bin/ls` at the first zero byte.
  The README says so; some will try anyway, and `cmp` on the binary catches it.
* **No check on `fclose(dst)`**: the `/dev/full` item is there for this.
  With a small source the program prints `copied N bytes` and exits 0.
* **`return` on the second failure without closing the first file**: harmless in a program that is about to end, and the habit the session is trying to prevent.
* **Printing `total` as `%d`**: fine until a file over 2 GiB.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./copy copy.c /dev/full` | `fclose: No space left on device`, exit status 255 |
| `./copy big.bin /dev/full`, 16 MiB | `fwrite: No space left on device` |
| `./my-ls` after `./copy /usr/bin/ls my-ls` | `Permission denied`; mode `-rw-rw-r--` against `-rwxr-xr-x` |
| 16 MiB, `BUFFER_SIZE` 1: `read`, `write`, time | 4,098, 4,097, 0.154 s |
| 16 MiB, `BUFFER_SIZE` 4,096 | 4,098, 4,097, 0.006 s |
| 16 MiB, `BUFFER_SIZE` 1,048,576 | 18, 32, 0.005 s |
| 1 MiB, `BUFFER_SIZE` 1, both streams unbuffered with `setvbuf()` | 1,048,578, 1,048,577, 0.29 s |
| 16 MiB, both streams with 64 KiB buffers | 258, 257 |
| `./copy same.c same.c` | `copied 0 bytes`, and the file is empty |
| `make test` | seven sizes and four failures, `PASSED` |

## Practical notes

* The program returns -1 on a failure, which the shell shows as 255; the usage error is `EXIT_FAILURE`, 1.
* A buffer of a megabyte does not belong on the stack as a habit; for the measurement it was made `static`.
* `/dev/full` exists on every Linux system; `man 4 full`.
* The times are with the file in the page cache; a first run on a file just created may be slower.
