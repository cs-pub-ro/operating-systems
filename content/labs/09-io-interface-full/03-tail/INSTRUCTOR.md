# Instructor Notes: The Last Lines of a File

## Purpose

`lseek()` and `read()` on a descriptor, used for the thing they are good at: getting at a part of a file without paying for the rest.
It is the hardest of the core exercises to get exactly right, because of the offsets: a block index against a file offset, the newline at the end of the file, the start of the file reached early.
The picture of the blocks in the README is worth drawing on the board with real numbers.

## Expected answers

* **TODO 1**: `open(argv[2], O_RDONLY)`, checked.
* **TODO 2**: `find_start()` as in the reference: `lseek(SEEK_END)` for the size, a loop that moves `pos` down a block at a time with `lseek(SEEK_SET)` and `read()`, a backwards scan of the block.
  `pread()` in the place of the pair is equally good, and then TODO 4 needs its `lseek()` for a different reason, or a `pread()` loop of its own.
* **TODO 3**: the call, and a check for -1.
* **TODO 4**: `lseek()` to the start, then a `read()` and `write()` loop to `STDOUT_FILENO`.
  A plain `write()` compared with `n` is accepted; `write_all()` is the reference.
* **TODO 5**: `close()`.

## Things students get wrong

* **No `lseek()` before the copy**, on the reasoning that `find_start()` "found the place".
  The output then starts in the wrong place, and how wrong depends on the file: with a small file, the search read the only block and left the pointer at the end, so nothing is printed.
  The README's last question is about this.
* **The last newline counted**: `./tail 1` prints nothing, `./tail 3` prints two lines.
* **Off by one in the return value**: the output starts with a newline, or is missing its first character.
* **`pos -= BLOCK_SIZE` without a thought for the start of the file**: `pos` goes negative, `lseek()` fails with *Invalid argument* on any file smaller than a block, which is every test file a student makes by hand.
  `off_t` is signed, so at least it does not wrap.
* **The index in the block compared with `size - 1`**, instead of the offset in the file: right only for a file of one block.
* **Reading the whole file from the start, counting lines, then reading again**: correct output.
  `strace` on the large file shows 19,000 reads, and the README asks for a screenful.
* **A loop that counts newlines across blocks with a counter that is reset per block.**
  Shows only with lines longer than a block, which is why the check with 10,000-character lines is there.

## Verified reference values

| Fact | Value |
| --- | --- |
| `./tail 3 big.txt`, 38,888,896 bytes | 3 `lseek`, 3 `read` on the file, 1 `write` of 24 bytes |
| Time for the same | 0.001 s |
| `seq 1 10 \| ./tail 3 /dev/stdin` | `lseek: Illegal seek`, exit status 255 |
| `./tail 0 file` | no output, no `read` on the file but the one that returns 0 |
| `make test` | seven files, seven counts each, `PASSED`; 4 `read` calls in all on the large file |

## Practical notes

* The program is `./tail <lines> <file>`, with no `-n`: parsing options is not the subject.
* `make test` uses `strace` for its last check, and skips it when `strace` is not installed.
* A file of long lines for the check: `awk 'BEGIN { for (i = 0; i < 20; i++) { for (j = 0; j < 1000; j++) printf "0123456789"; print "" } }' > long.txt`.
* Students who finish early can be pointed at `tail -f` in `FURTHER.md`: it is short, and it changes what "the end of a file" means to them.
