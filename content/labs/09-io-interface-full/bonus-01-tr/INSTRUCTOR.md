# Instructor Notes: Translating Characters

## Purpose

A bonus for students who finish the core exercises.
It is a filter: the loop of demo 01 on standard input, with a table lookup for each byte, plus the parsing of a short notation.
It introduces no new I/O calls; it shows a small, complete tool that works together with other programs in a pipeline.

## How the task usually goes

1. `expand_set()` takes the most time: the ranges, and the `-` at the start and at the end of a set.
   Students who first write it for `a-z`, then add the other cases one at a time and compare with `tr`, usually finish it.
1. Once the sets are expanded, the table is two loops.
   A student who searches SET1 for every byte of the input instead gets the right output from a slow program; this is the moment to explain the table.
1. The copy loop is the one from demo 01.

## Points to stress

* **A filter reads standard input and writes standard output**, and does not need to know what they are connected to.
* **A table built once reduces the work for each byte to one lookup.**
* **Bytes are not characters** once a text contains characters outside ASCII.

## Things students get wrong

* **A `char` buffer**: the bytes from `0x80` up become negative indices into the table; the 256-byte input of the test finds the error.
* **`unsigned char c` as the loop variable of a range**: a range that ends at the byte 255, `./my_tr $'a-\xff' x`, never ends.
* **The last character of SET2 not repeated**: `abc x` turns `a` into `x` and leaves `b` and `c` unchanged.
* **A `-` at the end treated as a range up to `'\0'`**: `a-` expands to nothing, or the program fails.
* **Comparing with `tr` without `LC_ALL=C`**: in a UTF-8 locale, GNU `tr` still works on bytes, but other implementations may not, and ranges may be ordered differently; the README asks students to set it.
* **`tr '-a' xy`**: GNU `tr` reads `-a` as an option; use `tr -- '-a' xy` for the comparison.

## Verified reference values

Measured on Ubuntu 24.04, gcc 13.3, glibc 2.39, GNU coreutils 9.4, x86-64.

| Fact | Value |
| --- | --- |
| `echo 'Hello, world!' \| ./my_tr a-z A-Z` | `HELLO, WORLD!` |
| ROT13, `A-Za-z N-ZA-Mn-za-m` | `Uryyb, jbeyq!`; twice, `Hello, world!` |
| `aa xy`, `abc x`, `abc xyz123` | `aa` → `yy`; `abcabc` → `xxxxxx`; `abcd` → `xyzd` |
| `z-a x` | `range 'z-a' goes backwards`, exit status 1 |
| `abc ''` | `SET2 must not be empty`, exit status 1 |
| 100 MB of random bytes | `my_tr` 0.17 s, 0.08 s with `-O2`; `tr` 0.08 s; 1,528 reads, 1,526 writes |
| 10 MB with a 1-byte buffer | 5.1 s |
| `echo 'ăâîșț' \| ./my_tr a-z A-Z` | unchanged |
| `make test` | 13 pairs of sets on all 256 byte values; 2 MB translated and translated back; a pipeline of two programs; 3 bad argument lists refused |

## Practical notes

* The skeleton builds, with warnings for the variables and functions the TODOs will use, and runs: it reads nothing and prints nothing.
* `test.sh` calls `tr --` and sets `LC_ALL=C` for the comparisons.
