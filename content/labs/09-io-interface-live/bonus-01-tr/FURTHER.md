# Going Further: Replace a Character

Optional.

## Things to try

1. **Translate sets**, as `tr` does: `./tr abc xyz` turns every `a` into `x`, every `b` into `y`, and every `c` into `z`.
   With a 256-byte table that you fill once, the loop over the block is a single line.
1. **Accept `-` as a file name** meaning the standard input or the standard output, and use the program in a pipeline: `cat input.txt | ./tr a o - - | head -n 1`.
1. **Observe a partial write.**
   In `write_all()`, print to the standard error every `write()` call that returns less than it was asked to write.
   Then write to a pipe with a slow reader, with the standard output set to non-blocking mode.
   The `fcntl()` manual page describes `O_NONBLOCK`; in that mode, `EAGAIN` is a normal result, not a failure.
1. **Delete a character**, as `tr -d` does.
   The block you write is shorter than the block you read.

## Questions to answer

* Why is it not an error when `read()` returns fewer bytes than requested, and how is that different from `write()` doing the same?
* You called `open()` with `O_CREAT` and no third argument, and the program compiled.
  Why?
* What are the permissions of the output file if it existed before the program ran?

## Discussion points

* **`write()` reports how many bytes it wrote, not whether the whole buffer was written.**
  Put the loop around every `write()` that may write to something other than a regular file.
* **The same loop works for every kind of channel.**
  With `-` for the standard streams, the program does not know whether it is reading from a file, a pipe or a terminal.

## References

* `man 2 write`: the paragraph on partial writes
* `man 2 fcntl`: `O_NONBLOCK`
* `man 1 tr`
