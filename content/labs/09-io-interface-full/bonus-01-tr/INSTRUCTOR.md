# Instructor Notes: Replace a Character

## Purpose

The system-call counterpart of `01-copy-file`, for students who finished the core: the same loop with `read()` and `write()`, the flags and the mode of `open()`, and the partial write.
Its last check, the same file as input and output, is the way into `bonus-02-tr-in-place`.

## Expected answers

* **TODO 1**: `open()` with `O_RDONLY`, and with `O_WRONLY | O_CREAT | O_TRUNC` and a mode.
* **TODO 2**: `while ((n = read(...)) > 0)`, a loop over the `n` bytes, `write_all()`; `n < 0` checked after the loop.
* **TODO 3**: `write_all()` as in the reference.
* **TODO 4**: `close()` twice.

## Things students get wrong

* **`size_t n`** for the result of `read()`: fine until a read fails.
* **`strlen(block)`** or a loop to a NUL in the translation: works on text, breaks on `big.bin`, and reads past the block when the block has no zero in it.
* **Writing `BLOCK_SIZE` bytes**: the padded copy of the first exercise, again.
* **`write_all()` that calls `write()` with `buf` and `len` unchanged** in the loop: correct when the first call writes everything, which is always, here.
  Reading the code is the only test; ask what the second call would send.
* **No mode with `O_CREAT`**: the compiler does not complain, because `open()` is variadic.
* **Running the last check on `input.txt` itself.**
  The README says to copy it first; have `printf` ready.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./tr a o input.txt output.txt` | `bonono bondono` |
| `./tr a o copy.txt copy.txt` | exit status 0, `copy.txt` of 0 bytes |
| Mode `0666`, `umask` `0002` | `-rw-rw-r--` |
| Mode `0644`, `umask` `0002` or `0022` | `-rw-r--r--` |
| `make test` | eleven checks, `PASSED` |

## Practical notes

* The executable is called `tr`, like the tool it imitates: it has to be run as `./tr`, and the README's comparisons run the real one as `tr`.
* A partial write is hard to produce on demand; do not try in the room.
  `FURTHER.md` has a way, with a pipe and a slow reader, for the curious.
