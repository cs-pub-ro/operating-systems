# Going Further: See the Output and Keep It

With answers.

## Things to try

1. **Add `-a`**, to append to the file and not empty it: `./tee -a build.log`.
   One flag of `open()` changes.

   `O_APPEND` in the place of `O_TRUNC`, chosen when the first argument is `-a`.
   With `O_APPEND` every `write()` goes to the end of the file, so two `tee -a` on one log do not overwrite each other.
1. **Write to several files**: `./tee one.txt two.txt three.txt`.
   Keep the descriptors in an array.

   An array of descriptors, one `open()` for each argument, and a loop over the array for each block read.
   A file that cannot be opened is reported, and the real `tee` goes on with the others and returns a non-zero status at the end.
1. **Go on when the reader leaves.**
   The real `tee` has `-p`, which keeps writing to the file after the standard output is closed.
   Ignore `SIGPIPE` with `signal(SIGPIPE, SIG_IGN)`, and decide what to do when `write()` fails with `EPIPE`.

   With `SIGPIPE` ignored, the `write()` to the standard output fails with `EPIPE`.
   The program then stops writing to the standard output, and goes on reading and writing to the file until the input ends.
   In `yes | ./tee out.txt | head -1` that means for ever, which is why this is an option of `tee` and not its default.
1. **Count the system calls**: `strace -c ./tee out.txt < big-file > /dev/null`.
   Compare the number of `read` calls with the size of the file divided by `BLOCK_SIZE`.
   Then do the same with the input coming from a pipe: `cat big-file | strace -c ./tee out.txt > /dev/null`.

   From a file, each `read()` returns a full block: for 13 MB, 3,260 calls, the size divided by 4,096, and twice as many `write` calls.
   From `cat`, the number depends on how much `cat` wrote before each `read()`: `cat` writes 128 KiB at a time and the pipe holds 64 KiB, so most reads are full blocks, and some are short.
   The output is the same in both cases.

## Questions to answer

* `read()` returned 100 bytes when you asked for 4,096.
  Is this the end of the input?

  **Answer:** No.
  On a pipe, a terminal or a socket, `read()` returns what is there.
  The end is a return value of 0, and nothing else.

* Why does `tee` write to the standard output before it writes to the file, and does the order matter?

  **Answer:** The reference writes to the standard output first so that the person watching sees the line as early as possible.
  The order matters when one of the two fails: with the output first, a reader that has left ends the program before the block reaches the file, as the real `tee` does by default.

* In `make 2>&1 | ./tee build.log`, what does `2>&1` do, and what would be missing from `build.log` without it?

  **Answer:** It makes descriptor 2 of `make` a copy of its descriptor 1, which is the pipe, so the errors go to `tee` as well.
  Without it, the errors of the compiler appear on the terminal and are not in `build.log`, which is the part of the log that one wants.

* In `yes | ./tee out.txt | head -1`, how large is `out.txt`, and why is it not one line?

  **Answer:** A few tens of kilobytes.
  `tee` copied blocks of `y` lines to the pipe and to the file while `head` was starting; the pipe to `head` holds 64 KiB, and `tee` was ended only at the first `write()` after `head` had gone.

## Discussion points

* **A filter reads descriptor 0 and writes descriptor 1.**
  The shell decides what the two are connected to.
* **A pipe has two ends, and each end reports that the other one is gone.**
  The reader gets 0 from `read()`.
  The writer gets a signal, `SIGPIPE`.
* **Reading in small pieces is normal.**
  Code that assumes a `read()` fills the buffer works on files and breaks on everything else.

## References

* `man 1 tee`
* `man 2 write`: the return value
* `man 7 pipe`
