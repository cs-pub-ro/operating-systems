# Going Further: Replace a Character

With answers.

## Things to try

1. **Translate sets.**

   ```C
   unsigned char table[256];

   for (i = 0; i < 256; i++)
   	table[i] = i;
   for (i = 0; from[i] != '\0' && to[i] != '\0'; i++)
   	table[(unsigned char) from[i]] = to[i];
   ```

   And in the loop over the block, `buf[i] = table[(unsigned char) buf[i]]`.
   The table has an entry for every value a byte can have, so the loop has no comparison in it, and the cost of a block no longer depends on how many characters are translated.
1. **Accept `-` for a file name.**

   `in = STDIN_FILENO` and `out = STDOUT_FILENO` in the place of the two `open()` calls, and no `close()` for them.
   Nothing else changes: `read()` and `write()` take a descriptor and do not care what is behind it.
   With `head -n 1` after it, the program is killed by `SIGPIPE` when `head` has its line and closes the pipe; that is how a pipeline stops early.
1. **See a partial write.**

   With the standard output a pipe, set non-blocking, and a reader that sleeps, `write()` of 4,096 bytes returns 4,096 until the pipe's buffer of 64 KiB is full, then a smaller number, the part that fitted, and then -1 with `EAGAIN`.
   A blocking `write()` to a pipe waits instead, and returns when everything has been taken, which is why partial writes are so rarely seen; a signal that interrupts the wait is the usual way to meet one.
1. **Delete a character.**

   Copy the bytes that stay to the front of the block and write that many:

   ```C
   for (i = 0, kept = 0; i < n; i++) {
   	if (block[i] != from)
   		block[kept++] = block[i];
   }
   ```

   A block may come out empty, and `write_all()` of 0 bytes is a loop that does not run.

## Questions to answer

* **Why is a short `read()` not an error, and how is it different from a short `write()`?**
  `read()` gives what there is: the end of a file, or what a pipe holds at the moment.
  The caller asked for "up to" that many.
  A short `write()` leaves bytes unsent that the caller meant to send, so the caller has to go on.
* **`open()` with `O_CREAT` and no third argument compiled.
  Why?**
  `open()` is declared with a variable number of arguments, since the mode is needed only when a file may be created.
  The compiler cannot check it; the kernel reads a third argument that was never passed, and the file gets permissions made of whatever was in that register.
* **What are the permissions of the output if it existed already?**
  The ones it had.
  The mode is used only when the file is created; `O_TRUNC` empties a file and changes nothing else about it.

## Discussion points

* **`write()` reports progress, not success.**
  The loop belongs around every `write()` that may go to something other than a regular file.
* **The same loop serves every channel.**
  With `-` for the standard streams, the program does not know whether it reads a file, a pipe or a terminal.
* **A table in the place of a test.**
  When the input is a byte, every possible answer fits in 256 entries.

## References

* `man 2 write`: the paragraph on partial writes
* `man 2 fcntl`: `O_NONBLOCK`
* `man 7 pipe`: the capacity of a pipe
* `man 1 tr`
