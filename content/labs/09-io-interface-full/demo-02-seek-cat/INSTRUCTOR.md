# Instructor Notes: A `cat` That Starts in the Middle

## Purpose

The demo shows the offset, the one piece of state that `read()` and `write()` use without taking it as an argument.
Students should leave knowing the three whences, that `lseek()` to the end returns the size, that seeking past the end is allowed and seeking a pipe is not, and that the offset belongs to the open file description, which `fork()` and `dup()` share.

## Sequencing

1. **Run the skeleton first**: it prints nothing, reports that the file is 0 bytes long, and reports that the offset went from 0 to 0.
   Ask what a program that reads from byte 7 needs.
1. **TODO 1, `parse_offset()`**: write it with `strtoll()` and the end pointer.
   Ask what `atoi("12abc")` returns; it returns 12 without an error, which is why the program uses `strtoll()`.
1. **TODO 2, the size**: `lseek(fd, 0, SEEK_END)`.
   Point out that this is a way to get the size of a file without `fstat()`.
1. **TODO 3, the seek and the copy**: `lseek(fd, offset, SEEK_SET)`, then the loop of demo 01 unchanged, then `lseek(fd, 0, SEEK_CUR)`.
   Run it on `hello.txt` with the offsets 0, 7, 13, 14 and 1000.
1. **`strace -e trace=lseek,read`** on one run.
   The reads take no position; the last `lseek()` shows that they advanced the offset.
1. **A pipe**: `cat hello.txt | ./seek_cat /dev/stdin 3` fails with `Illegal seek`.
   Then run `./seek_cat /dev/stdin 3 < hello.txt`, which works: with `<`, the shell gives the program the file itself, not a pipe.
1. **Where the offset is kept**: the shell example of the README, `{ read -r line; ...; cat; } < ten.txt`.
   It takes thirty seconds and shows a shared open file description directly.

## Points to stress

* **`read()` and `write()` work at the offset, and advance it.**
* **`lseek()` returns the new offset, counted from the start**, as an `off_t`, or -1 on failure.
* **Seeking past the end is allowed, before the start is not, and a pipe has no offset.**
* **The offset is stored in the open file description**, between the descriptor and the file: two `open()` calls give two offsets, `dup()` or `fork()` gives one shared offset.

## Things students get wrong

* **`atoi()`**: `./seek_cat hello.txt abc` prints the whole file from offset 0, without an error.
* **The `lseek()` to the end, without an `lseek()` back**: the copy starts at the end and prints nothing for every offset.
  Let students make this mistake: the program appears correct for offsets past the end.
* **`if (lseek(...) == 0)` as the success check**: wrong for every offset except 0.
* **`off_t` printed with `%d`**: a compiler warning, and wrong values for large files; cast to `long long` and print with `%lld`.
* **Expecting an error past the end**: there is none, as the README says; ask what a `write()` at that offset would do.
* **`/dev/stdin` is a pipe or a file, depending on how the program was started.**
  A student who sees it work with `<` and fail with `|` has found the point of that step, not a bug.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./seek_cat hello.txt 7` | `world!`; `printed 7 bytes; the offset went from 7 to 14` |
| `./seek_cat hello.txt 14`, and `1000` | nothing printed, a message on standard error, exit status 0 |
| `cat hello.txt \| ./seek_cat /dev/stdin 3` | `/dev/stdin: Illegal seek`, exit status 1 |
| `./seek_cat /proc/self/status 10` | `/proc/self/status: Invalid argument`, exit status 1 |
| `-1`, `+5`, `' 5'`, `abc`, `''`, `12abc`, `99999999999999999999` | refused, exit status 1 |
| `strace -e trace=lseek,read` | `lseek(3, 0, SEEK_END) = 14`, `lseek(3, 7, SEEK_SET) = 7`, two reads, `lseek(3, 0, SEEK_CUR) = 14` |
| `bash -c '{ read -r line; } < ten.txt'` under `strace` | `read(0, ..., 4096) = 21`, then `lseek(0, -19, SEEK_CUR) = 2` |
| `make test` | 8 offsets on a text file and a binary file, identical to `tail -c +N`; 7 bad arguments refused; a pipe refused |

## Practical notes

* The skeleton builds, with warnings for the variables the TODOs will use, and runs: it prints nothing, treats every file as empty, and reports offset 0.
* `test.sh` uses `tail -c +N` as the reference; `tail` counts bytes from 1, so offset N of `seek_cat` is `tail -c +(N+1)`.
* The `isdigit()` check is the shortest way to refuse the input that `strtoll()` accepts silently (a sign, leading blanks).
  A student who checks `value < 0` instead accepts `+5`, `' 5'` and `-0`, which does no harm, but fails `make test` on the first two, which the test expects to be refused.
