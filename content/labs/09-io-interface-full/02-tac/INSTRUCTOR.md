# Instructor Notes: The Lines of a File, Last to First

## Purpose

`fseek()` and `ftell()` used for something, right after the demo that introduced them: the size of a file, and going back to its start.
The walk backwards is the same as in session 03's `04-reverse-lines`, where it was given; students who kept that file have it, and may use it.
What is new is that the reading is theirs, and that the input may refuse to be seeked.

## Expected answers

* **TODO 1**: `fopen()`, checked.
* **TODO 2**: `fseek(SEEK_END)`, `ftell()`, `fseek(SEEK_SET)` or `rewind()`.
* **TODO 3**: `malloc(size)`, one `fread()` for `size` bytes, compared with `size`; an empty file handled before either.
* **TODO 4**: a backwards loop that prints `[i, end)` when `text[i - 1]` is a newline, then `[0, end)`.
  Equally good: collecting the line starts in an array first, or replacing newlines with NULs and using `fputs()`, as long as the last line without a newline still comes out as `tac` gives it.
* **TODO 5**: `free()`, `fclose()`, on the failing ways out as well.

## Things students get wrong

* **No seek back to the start.**
  `fread()` returns 0 and the program prints nothing.
  The most common mistake by far; `ftell()` printed before the `fread()` settles it.
* **The newline at the end of the file treated as the start of a line**: an empty line at the top of the output.
* **An extra newline after a last line that has none**, to "fix" the output.
  It is then different from `tac`'s, and `cmp` says so.
* **`printf("%s", text + i)`**: prints from `i` to wherever a zero byte happens to be, usually past the end of the buffer.
  Valgrind reports the read; a student who has one more byte in the buffer for a NUL will see every line followed by all the lines after it.
* **`fseek()` not checked**: on the pipe, `ftell()` then returns -1, and `malloc(-1)` fails with a message about memory that sends the student in the wrong direction.
* **`int` for the size**: `ftell()` returns `long`.
* **`malloc(0)` returning `NULL` treated as an error**: does not show with glibc, which returns a pointer; the README asks for the decision anyway.

## Verified reference values

| Fact | Value |
| --- | --- |
| `seq 1 5000000 > big.txt` | 38,888,896 bytes |
| `./tac big.txt`: `read`, `lseek`, `write` | 4, 2, 9,495 |
| Time, `./tac big.txt > /dev/null` against `tac` | 0.05 s against 0.02 s |
| `seq 1 10 \| ./tac /dev/stdin` | `fseek: Illegal seek`, exit status 255 |
| `printf 'first\nsecond' \| tac` | `secondfirst` and a newline |
| `make test` | eight files and two refusals, `PASSED` |

## Practical notes

* glibc does not call `lseek()` with `SEEK_END` for the `fseek()`; it takes the size from `fstat()`, seeks to the last block boundary before the end and reads from there.
  The two `lseek` calls in the trace are that one and the seek back to 0, and the big `read` is for 38,887,424 bytes, the file less its last 1,472.
* The comparison in the README uses `<( )`, process substitution, which is bash; in another shell, write the two outputs to files.
* With `stdout` on a terminal the buffer is flushed at every newline, and the count of writes is the number of lines: time and count with the output sent to `/dev/null` or to a file.
