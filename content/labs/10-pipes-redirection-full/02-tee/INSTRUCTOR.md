# Instructor Notes: See the Output and Keep It

## Purpose

This exercise shows a pipeline from the inside.
The code is session 09's copy loop with a second `write_all()`; students who did `bonus-01-tr` there have written all of it before.
What is new is behaviour: a `read()` that returns early, and a program that is ended by a signal when its reader leaves.

## Expected answers

* **TODO 1**: `open()` with `O_WRONLY | O_CREAT | O_TRUNC` and a mode.
* **TODO 2**: `write_all()` as in the reference.
* **TODO 3**: the `read()` loop with two `write_all()` calls, and a check for `n < 0` after it.
* **TODO 4**: `close()`.

## Things students get wrong

* **`fread()`/`fwrite()` or `fgets()`/`printf()`**: correct bytes, and nothing on the screen until the buffer fills or the input ends.
  The `sleep 2` check shows it; `fgets()` also breaks on binary input.
* **A loop that reads until the buffer is full** before it writes: the same symptom.
* **Writing `BLOCK_SIZE` bytes** and not `n`.
* **`write_all()` that passes `buf` and `len` unchanged** on each turn.
* **`O_CREAT` without a mode.**
* **Treating a short `read()` as the end.**

## Verified reference values

| Fact | Value |
| --- | --- |
| `yes \| ./tee out.txt \| head -1`, `PIPESTATUS` | `141 141 0` |
| `out.txt` after it | 45,056 bytes on one run; it varies |
| 13 MB from a file, `strace -c` | 3,260 `read`, 6,516 `write` |
| `(echo one; sleep 2; echo two) \| ./tee out.txt` | the two lines two seconds apart |
| `make test` | eleven checks, `PASSED` |

## Practical notes

* The directory has a program named `tee`; `./tee` is the student's and `tee` is the system's, and mixing them up hides bugs.
* `make clean; make 2>&1 | ./tee build.log` rebuilds `tee` while it runs, which works on Linux because the running program keeps its old file; it is still better to try the check with another project's `make`, or with `ls -lR /usr/include`.
* `PIPESTATUS` is `bash`; `zsh` has `pipestatus`.
