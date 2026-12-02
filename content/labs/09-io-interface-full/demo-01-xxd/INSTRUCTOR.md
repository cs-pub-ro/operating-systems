# Instructor Notes: One Hex Dump, Three Ways

## Purpose

The first time students write file I/O in these sessions, and the map of the session: three interfaces, one result.
The code is short, three loops of ten lines; the time goes into the calls around the loops and into the table of system calls at the end.
Students should leave able to say what a `FILE` adds to a file descriptor, and what a mapping takes away.

## Sequencing

1. **Run `xxd` on a small file**, `hexline.h` will do, and read one line of the output together: offset, bytes, characters.
   Say that `format_line()` makes that line and is written, so that everything typed today is I/O.
1. **`xxd_stdio.c`**, typed together.
   Declare the variables as they become needed.
   Stop at `fread()`'s four arguments, at the short last group, at `ferror()`, and at the check on `fclose()`.
   Compare with `xxd` through `cmp`.
1. **`xxd_syscall.c`**, by translating the first, line by line.
   `"w"` becomes three flags and a mode; leave the mode out once and show the permissions of the file that results.
   Print the two descriptors: 3 and 4.
1. **`xxd_mmap.c`**, the longest.
   Write the two `open()` calls with `O_WRONLY` for the output and let `mmap()` fail; then leave `ftruncate()` out and let the program die with a bus error.
   Both failures teach more than the explanation does.
1. **The table.**
   `head -c 16M /dev/urandom > big.bin`, then each program under `strace -c`, then under `time`.
   Have the room predict the number of `read` calls of each before the run.

If time is short, type the first two and show the third from the full directory; do not skip the table.

## Points to hammer

* **A `FILE` is a descriptor and a buffer.**
  `fread()` of sixteen bytes is a function call; one in 256 of them becomes a system call.
* **Sixteen bytes per system call is what not to do.**
  `xxd_syscall` is the bad example, on purpose; programs that use `read()` directly use large blocks.
* **`fclose()` can fail, and `close()` after `write()` hardly can**, because only one of the two still has data to deliver.
* **A mapping needs the size in advance.**
  Reading: `fstat()`.
  Writing: `ftruncate()`, and a size computed before any output exists.
* **0 and -1.**
  `read()` says which; `fread()` needs `ferror()`.

## Things that go wrong in the room

* **`fread(data, BYTES_PER_LINE, 1, in)`**, size and count swapped: the return value is 0 or 1, and the last, short line of every file is lost.
  Worth doing on purpose and comparing with `xxd`.
* **Sixteen bytes formatted where `n` were read**: garbage at the end of the last line.
* **`open()` with `O_CREAT` and no third argument**: the file gets whatever was on the stack as permissions, often none at all, and the second run fails with *Permission denied*.
* **`O_WRONLY` for a mapped output**: `mmap: Permission denied`.
* **No `ftruncate()`**: `Bus error` on the first `memcpy()`.
* **`MAP_PRIVATE` for the output**: the program runs, and the file is 68 bytes times nothing: full of zeros.
* **`mmap()` on an empty file**: `Invalid argument`.
  The reference tests for a size of 0.
* **Testing with a text file only.**
  A random file exercises the dots in the character column, and `hexline.c` is right about them; the point is to get students used to binary test inputs.

## Verified reference values

AMD Ryzen 9 9900X, NVMe disk, Linux 6.14, glibc 2.41; input of 16 MiB from `/dev/urandom`.

| Fact | Value |
| --- | --- |
| Size of the dump of 16 MiB | 71,303,168 bytes (1,048,576 lines of 68) |
| `xxd_stdio`: `read`, `write`, time | 4,098, 17,408, 0.13 s |
| `xxd_syscall`: `read`, `write`, time | 1,048,578, 1,048,576, 0.39 s |
| `xxd_mmap`: `read`, `write`, time | 1, 0, 0.13 s |
| `xxd_mmap`: other calls | 2 more `mmap`, 2 more `munmap`, 1 `ftruncate` |
| `make test` | sizes 0, 1, 15, 16, 17, 4095, 4096, 4097, 100000, three programs, `PASSED` |

## Practical notes

* The programs take an output file rather than writing to the standard output so that the third one can map it; `demo-02-xxd-range` writes to the standard output.
* The dump is compared with `cmp`, not `diff`: it is quiet when the files are equal and says where the first difference is when they are not.
* `*.dump` is in `.gitignore`.
* Under `strace -c` the times are several times longer and say nothing; time the programs without it.
