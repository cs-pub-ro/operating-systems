# Instructor Notes: The Last Lines of a File

## Purpose

The exercise uses `lseek()` to read a file in an order the program chooses.
Students should leave knowing that a program can read the end of a file without reading its start, that the cost then depends on the output and not on the size of the file, and that an input with no offset needs a different method.

## How the task usually goes

1. Students read the given `tail_stream()` first, and some want to use it for files too.
   Show them the 79 MB file: `find_start()` reads it with three reads, `tail_stream()` reads all of it.
1. `find_start()` is the main work of the exercise.
   Suggest writing the scan for a file that fits in one block first, then adding the loop over blocks.
1. Most first versions print one line too few.
   Ask what the last byte of the file is.
1. The live half has no `make test`; the small files in `Check Your Work` find almost every error, and the block-edge file finds the rest.
1. If there is time for one discussion with the whole group, discuss the three kinds of standard input.

## Points to stress

* **`lseek(fd, 0, SEEK_END)` returns the size and also tells whether the input can be seeked.**
* **The cost of a backward scan depends on the output, not on the input.**
* **A pipe and a terminal have no offset**, so a program must handle them some other way; `< file` is not a pipe.

## Things students get wrong

* **The final newline counted as a line**: N - 1 lines printed.
* **The final newline skipped as "the first newline found"**: wrong on a file that does not end with a newline; `no-final-newline` shows it.
* **`size_t i` in the backward loop**: `i >= 0` is always true, and the loop reads before the start of the block, or never ends.
  `-Wextra` warns about the comparison; show students the warning.
* **The first block treated as `BLOCK_SIZE` long**: `pos` becomes negative, and `lseek()` fails with `EINVAL` on any file smaller than a block.
* **`read()` instead of `read_full()` for the block**: a local file never returns a short block, so the error does not show here; explain why the program uses `read_full()` anyway.
* **The returned offset off by one**: the output starts with the newline before the first line, or the first line loses its first character.
* **`lines == 0` not handled**: the loop searches the whole file for the 0th newline, does not find it, and prints the whole file.
* **Comparing the outputs by reading them**: three empty lines and two empty lines look the same on the screen; use `cmp`.

## Verified reference values

Measured on Ubuntu 24.04, gcc 13.3, glibc 2.39, GNU coreutils 9.4, x86-64, with the files in the page cache.

| Fact | Value |
| --- | --- |
| `seq 1 1000000 > big.txt` | 6,888,896 bytes |
| `./my_tail big.txt` under `strace` | `lseek` to the end, one block read at 6,884,800, then 71 bytes from 6,888,825: three reads |
| The same on `seq 1 10000000`, 78,888,897 bytes | three reads, no measurable time |
| `-n 1000000` on the 79 MB file | 3,910 reads, 1,956 `lseek()` calls, 0.02 s; GNU `tail` 0.01 s |
| `cat big.txt \| ./my_tail`, 6.9 MB | `lseek` fails with `ESPIPE`; 108 reads |
| The 79 MB file through a pipe | `my_tail` 0.13 s, 77,752 KiB; GNU `tail` 0.12 s, 1,800 KiB |
| `seq 1 100000000 \| ./my_tail` | 1.54 s, 867,640 KiB |
| The final newline counted as a line | `-n 2` on `1\n2\n3\n` prints `3`; `-n 1` prints nothing |
| `make test` | 8 files × 11 values of N × 3 ways identical to `tail`; the default of 10 lines; at most 3 reads for 10 lines of a 14.9 MB file; 3 bad values of `-n` refused; a missing file reported |

## Practical notes

* The skeleton builds and runs: `find_start()` returns 0 and `tail_seekable()` prints nothing, so a file prints nothing, while a pipe goes to the given `tail_stream()` and already works.
  If a student sees `cat big.txt | ./my_tail` work before writing any code, they have found the fallback; ask them why it works.
* `test.sh` counts only the reads made after the file is opened: the dynamic loader reads the C library through its own descriptor 3 first, and counting that read would make the limit depend on the system.
* To end typed input, press Ctrl-D at the start of a line, or twice in the middle of one.
