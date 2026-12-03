# Instructor Notes: A Minimal `cat`, Three Ways

## Purpose

The demo shows the two sets of file calls side by side, on the simplest program that uses them, and makes students count system calls with `strace -c`.
Students should leave with three facts.
A stream is a descriptor and a buffer in the C library, and the library chooses the size of the buffer.
`read()` and `write()` move the number of bytes they return, which can be less than requested.
A mapping gives access to a file as memory, but needs the size of the file.

## Sequencing

1. **`cat_stdio.c` first**, because students already know these calls.
   Three TODOs: `fopen()`, the `fread()`/`fwrite()` loop with `ferror()`, `fclose()`.
   Run it on `big.txt` and compare the copy with `cmp`.
1. **`cat_syscall.c`**: `write_all()` first, then `open()`, the loop, `close()`.
   Before writing `write_all()`, ask why it needs a loop; let the students discuss it, then show the answer in `man 2 write`: "the number of bytes written may be less than count".
   Ask what `read()` returns at the end of the file, and what it returns with a 64-byte buffer when 10 bytes are left.
1. **`cat_mmap.c`**: `open()` and `fstat()`, `mmap()`, one `write_all()`, `munmap()`.
   Show the two given checks, `S_ISREG()` and the size of 0, and ask what each one is for before explaining it.
1. **Time and count** on the projector: `time` and `strace -c` for each of the three programs.
   Write the three counts on the board.
   Ask why the stream version, which asks for 64 bytes at a time, makes reads of 4096 bytes.
1. **`make -B BUF_SIZE=65536`**, and count again.
   The two loops now make about the same number of calls: the stream's buffer matters only when the program's buffer is small.
1. **`./cat_mmap /proc/self/stat`** prints nothing, and the other two print the file.
   Ask why; the answer is the size, which `/proc` reports as 0.

## Points to stress

* **A `FILE *` is a descriptor and a buffer.**
  `fileno(f)` returns the descriptor.
* **The owner of the buffer decides the number of system calls**: the program for `read()`, the C library for `fread()`.
* **Check the count that `read()` and `write()` return.**
  Write exactly the bytes that were read, and write again the bytes that were not written.
* **`mmap()` fails with `MAP_FAILED`**, not `NULL`, and refuses a length of 0.

## Things students get wrong

* **`fread(buffer, sizeof(buffer), 1, f)`**: the size and the count swapped.
  The call returns a number of whole 64-byte items, 1 or 0, not a number of bytes.
  Written back with `fwrite(buffer, 1, n, stdout)`, the copy has one byte per block, and the last part of the file, less than 64 bytes, is lost.
  `cmp` shows it immediately.
* **`write(1, buffer, sizeof(buffer))`** instead of `n`: extra bytes after the last real byte, at the end of the copy.
* **`while (read(...) > 0)` without keeping the count**: the same extra bytes.
* **`if (map == NULL)`**: never true; a failed `mmap()` then crashes in `write()`.
* **No check for a size of 0**: `mmap()` fails with `Invalid argument` on an empty file.
* **Timing with the output sent to `/dev/null`**: `cat_mmap` appears to take no time, because nothing reads the mapped pages.
  Time the programs with the output sent to a file.
* **`strace -c` without redirecting the program's output**: 79 MB are printed on the terminal, and the summary scrolls out of view.
  `strace -c -o summary.txt ./cat_syscall big.txt > copy.txt` keeps the two apart.

## Verified reference values

Measured on Ubuntu 24.04, gcc 13.3, glibc 2.39, x86-64, an Intel Core Ultra 7 165H with 22 logical CPUs, ext4 on NVMe, with `big.txt` in the page cache.

| Fact | Value |
| --- | --- |
| `seq 1 10000000 > big.txt` | 78,888,897 bytes |
| `cat_syscall`, 64-byte buffer | 1,232,642 reads, 1,232,640 writes; 1.86 s |
| `cat_stdio`, 64-byte buffer | 19,262 reads, 19,260 writes, of 4096 bytes; 0.16 s |
| `cat_mmap` | 1 write; 0.06 to 0.11 s; 1,271 minor faults; 77,968 KiB maximum resident |
| `cat_syscall`, 64 KiB buffer | 1,206 reads, 1,204 writes; 0.08 s |
| `cat_stdio`, 64 KiB buffer | 1,207 reads, 2,408 writes (4,096 then 61,440 bytes); 0.09 s |
| GNU `cat` to a file on the same file system | 2 `copy_file_range()`, no `write()`; 0.05 s |
| `cat_stdio` with `stdout` unbuffered | 1,232,640 writes; 1.49 s |
| `cat_mmap big.txt > /dev/null` | no measurable time, 66 minor faults |
| `./cat_mmap /proc/self/stat` | nothing printed, exit status 0 |
| `echo hi \| ./cat_mmap /dev/stdin` | `/dev/stdin: not a regular file`, exit status 1 |
| `make test` | 3 programs × 5 inputs identical to the output of `cat`, also through a pipe; a missing file reported; a pipe refused by `cat_mmap` |

## Practical notes

* The skeletons build, with warnings about unused variables, and print nothing until their TODOs are done; `cat_mmap` reports `not a regular file` and a bad descriptor until TODO 1 is done.
* `BUF_SIZE` is a `make` variable; rebuilding with a new value needs `make -B`, because the sources have not changed.
* `make clean` removes `big.txt` and `copy.txt`, and both are git-ignored.
* `/usr/bin/time` is the program from the `time` package, not the shell keyword; `check-prerequisites.sh` checks for it, for session 01 and for this session.
