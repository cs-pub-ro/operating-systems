# Going Further: Replace a Character

Optional.

## Things to try

1. **Translate sets**, as `tr` does: `./tr abc xyz` turns every `a` into `x`, every `b` into `y`, every `c` into `z`.
   A table of 256 bytes, filled once, makes the loop over the block one line.
1. **Accept `-` for a file name** to mean the standard input or the standard output, and use the program in a pipeline: `cat input.txt | ./tr a o - - | head -n 1`.
1. **See a partial write.**
   Print, to the standard error, every call in `write_all()` that returns less than it was given.
   Then write to a pipe whose reader is slow, with the standard output made non-blocking: the manual page of `fcntl()` has `O_NONBLOCK`, and `EAGAIN` is then an answer, not a failure.
1. **Delete a character**, as `tr -d` does.
   The block that goes out is shorter than the block that came in.

## Questions to answer

* Why is `read()` returning fewer bytes than asked not an error, and how is it different from `write()` doing so?
* `open()` was given `O_CREAT` and no third argument, and the program compiled.
  Why?
* What are the permissions of the output file if it existed before the program ran?

## Discussion points

* **`write()` reports progress, not success.**
  The loop belongs around every `write()` that may go to something other than a regular file.
* **The same loop serves every channel.**
  With `-` for the standard streams, the program does not know whether it reads a file, a pipe or a terminal.

## References

* `man 2 write`: the paragraph on partial writes
* `man 2 fcntl`: `O_NONBLOCK`
* `man 1 tr`
