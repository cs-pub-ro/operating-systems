# Instructor Notes: A Hex Dump of a Part of a File

## Purpose

The file pointer, as something a program sets.
Three small TODOs on top of the loop of the first demo, which is given, and one `strace` at the end that shows `fseek()` becoming `lseek()` with numbers the program never wrote.
`02-tac` and `03-tail` both start from here.

## Sequencing

1. **Run the skeleton**: it dumps the whole file, whatever the offset.
   Run `xxd -s 4096 -l 64 /usr/bin/ls` next to it, as the target.
1. **TODO 1**, with `SEEK_SET` only at first.
   Run with offsets 0, 16, 4096: the bytes are right, the offsets in front of the lines are not.
1. **Fix the printed offset by setting `pos = offset`**, then add the negative offsets with `SEEK_END`, and watch that fix break.
   That is the motivation for **TODO 2**, `ftell()`.
1. **TODO 3**, the length.
   Ask for a length of 20 and look at the second line.
1. **The three `whence` values on the board**, with one use each.
   `SEEK_CUR` is not used here; say that `bonus-02-tr-in-place` uses it.
1. **`strace -e trace=lseek,read`** with an offset of a million.
   Ask what the 576 is before explaining it.
1. **`echo hi | ./xxd_range /dev/stdin 1`**: *Illegal seek*.
   A pipe has no positions; connect it to the two families of channels of the lecture.

## Points to hammer

* **Seeking reads nothing.**
  It changes a number in the kernel.
* **The pointer belongs to the open file**, and every read and write moves it.
  This sentence carries `04-persistent-db`.
* **`ftell()` after `SEEK_END` is how a `FILE` is asked for its size.**
* **Past the end is allowed, before the start is not.**
* **Not everything can be seeked**: a pipe, a terminal, a socket.

## Things that go wrong in the room

* **`fseek(in, -offset, SEEK_END)`** with an offset that is already negative: the pointer goes past the end and the program prints nothing, without an error.
* **`SEEK_END` with a positive offset**, for the same silent result.
* **Not checking `fseek()`**: on a pipe the program then dumps from wherever the pipe is, with offsets that mean nothing.
* **`length` decremented by sixteen** instead of by `n`: wrong only on the last, short line, and only as an unsigned wrap-around if `length` was declared `size_t`.
  The skeleton declares it `long`.
* **Reading sixteen bytes and printing fewer** for the last line: the output is right, and it is worth asking where the file pointer is afterwards.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./xxd_range big.bin 1000000 32`, system calls | `lseek(3, 999424, SEEK_SET)`, `read` of 576, `read` of 4096 |
| `./xxd_range big.bin -100 32`, 16 MiB file | `lseek(3, 16773120, SEEK_SET)`, `read` of 3996, `read` of 4096 that returns 100 |
| Offset before the start of the file | `fseek: Invalid argument`, exit status 255 |
| A pipe as input | `fseek: Illegal seek`, exit status 255 |
| Offset past the end | no output, exit status 0, as `xxd` |
| `make test` | 13 offsets, 8 lengths, `PASSED` |

## Practical notes

* For `SEEK_END` glibc does not call `lseek()` with `SEEK_END`: it takes the size from `fstat()` and seeks to an absolute, block-aligned position.
  Students who expect to see `SEEK_END` in the trace will not.
* The alignment to 4,096 and the read-ahead are glibc's behaviour on this version; the numbers may differ on another C library, and the argument does not.
* `hexline.c` and `hexline.h` are copies of the ones in `demo-01-xxd`: every task directory is freestanding.
