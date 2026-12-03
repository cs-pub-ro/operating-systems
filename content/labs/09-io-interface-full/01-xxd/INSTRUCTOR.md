# Instructor Notes: A Hex Dump

## Purpose

The exercise shows short reads in a program small enough to have no other difficulty, and gives students a tool they will use for the rest of the course.
Students should leave knowing that `read()` returns the bytes that are available, not the number requested, that a program correct on files can be wrong on a pipe, and how to read a hex dump.

## How the task usually goes

1. Most students write `print_line()` first, because its output is visible, and leave `read_full()` as a single `read()`.
   Their output then matches `xxd` on every file they try.
1. The `Check Your Work` item with `(printf abc; sleep 1; printf def)` makes the single `read()` fail: it prints two short lines, `abc` at offset 0 and `def` at offset 3.
   This is the purpose of the exercise; let students find it, then ask why the file did not show the problem.
1. The live half has no `make test`, so the pipe is the only check there that finds the problem.
   Point students who are stuck to that item rather than to the code.

## Points to stress

* **`read()` returns the bytes that are available**, at most the count requested, and fewer from a pipe or a terminal before the end of the input.
* **A return value of 0 means the end of the input**, and nothing else does.
* **A record of fixed size needs a loop around `read()`**, the reading counterpart of `write_all()`.
* **Compare outputs with a program**, `diff <(...) <(...)` or `cmp`, not by reading them: a missing space in the last line is not visible on the screen.

## Things students get wrong

* **The characters of the last line in the wrong column**: a loop over the `n` bytes instead of the 16 columns, or the group space printed only for the bytes that exist.
  Files of 1, 15 and 17 bytes show the problem.
* **`printf("%x", ...)` without `02`**: `a` instead of `0a`.
* **A `char` buffer** instead of `unsigned char`: `ffffffe2` for the bytes from `0x80` up; the test with all 256 byte values in `make test` finds it, and so does an executable.
* **`isprint()`** instead of the explicit range: it gives the right result in the `C` locale, which the program uses because it never calls `setlocale()`; explain in one sentence why the range is written out.
* **`read_full()` that returns 0 when the input ends after some bytes**: the short last line is lost.
  A file of 17 bytes shows one line instead of two.
* **`read_full()` that keeps looping when `read()` returns 0**: the program never ends, on any input.
* **The pipe check without the `sleep`**: the output of the three `printf` commands arrives at once, and a single `read()` gets all of it; the `sleep` is what splits the input.
* **`strace -c` with the dump printed on the terminal**: send the dump to `/dev/null`, or use `-o`.

## Verified reference values

Measured on Ubuntu 24.04, gcc 13.3, glibc 2.39, xxd 2023-10-25, x86-64, with the files in the page cache.

| Fact | Value |
| --- | --- |
| `echo 'Hello, world!' \| ./my_xxd` | `00000000: 4865 6c6c 6f2c 2077 6f72 6c64 210a       Hello, world!.` |
| `(printf abc; sleep 1; printf def) \| ./my_xxd` | one line, `abcdef`; a single `read()` gives two lines, at offsets 0 and 3 |
| `seq 1 1000000 > big.txt` | 6,888,896 bytes |
| `strace -c ./my_xxd big.txt > /dev/null` | 430,558 reads, 7,148 writes of 4,096 bytes |
| `seq 1 10000000`, 78,888,897 bytes | `my_xxd` 8.2 s (6.7 `user`, 1.5 `sys`), 4,930,560 reads; `xxd` 1.24 s, 19,262 reads |
| The same, `my_xxd` built with `-O2` | 7.1 s |
| The same, reading through `fdopen()` and `fread()` | 6.0 s, 19,262 reads |
| The same, 64 KiB reads and lines built in an array | 0.26 s, 1,206 reads, 1,204 writes |
| `printf 'one\r\ntwo\r\n' \| ./my_xxd` | `6f6e 650d 0a74 776f 0d0a` |
| The first line of any ELF file | `7f45 4c46 0201 0100 ...  .ELF............` on x86-64 |
| `make test` | sizes 0 to 33, all 256 byte values, 100,003 random bytes, a text file, standard input from a file and from a pipe that delivers the input in parts, a missing file |

## Practical notes

* The skeleton builds and runs: `read_full()` is a single `read()`, so the dump is correct on files once `print_line()` is written, and only the pipe check fails.
  This is intended.
* `print_line()` prints nothing in the skeleton, so the skeleton prints nothing.
* The pipe test in `test.sh` sleeps 0.2 s twice; it has always worked here, but on a heavily loaded machine the parts could arrive together.
* `xxd` is part of `vim` on most distributions, and a separate package on Debian and Ubuntu; `check-prerequisites.sh` checks for it.
