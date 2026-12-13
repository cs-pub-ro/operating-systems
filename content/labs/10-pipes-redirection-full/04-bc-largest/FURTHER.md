# Going Further: Talk to a Calculator

With answers.

## Things to try

1. **Send everything first.**
   Write all the formulas, close `out`, and only then read all the results.
   It works for eight formulas.

   A loop of `fprintf()`, then `fclose(out)`, then a loop of `fgets()`.
   The `fclose()` flushes, so no `fflush()` is needed, and it works: eight formulas are about a hundred bytes, and they fit in the pipe while `bc` works.
   The results cannot be matched to formulas one by one if a formula has no result, and the parent cannot choose a formula based on an earlier answer.
1. **Make it block.**
   Keep the "send everything first" version, and send the same formula 20,000 times.
   The program stops and never ends.
   Use `ls -l /proc/<pid>/fd` and `strace -p <pid>` on both processes to see which call each one is in.

   `bc` reads formulas and writes results into the second pipe, which the parent does not read yet.
   After about 64 KiB of results that pipe is full, and `bc` is blocked in `write()`.
   `bc` no longer reads, so the first pipe fills too, and the parent is blocked in `write()`.
   `strace -p` shows one `write` call in each process, neither returning: a deadlock.
   The size of the data decides, which is why it passes every small test.
   The fixes are to take turns, as the exercise does, or to read and write at the same time, with a second thread or with `poll()`.
1. **Add a formula with a mistake**, such as `"2 +* 3"`, to the array of the original program.
   See where the message of `bc` goes, and what your program waits for.

   `bc` prints `(standard_in) 1: syntax error` on its standard error, which is the terminal, and nothing on its standard output.
   The parent is in `fgets()`, waiting for a result that will not come, and `bc` is in `read()`, waiting for the next formula.
   A real protocol needs an answer for every request, errors included; with `bc`, one way is to send `print "end\n"` after each formula and read up to that line.
1. **Ask for more digits**: send `scale=50` as the first line.
   This line has no result, so your program must not wait for one.

   `scale=50` is an assignment, and `bc` prints nothing for it.
   The parent sends it with `fprintf()` and `fflush()` and does not call `fgets()` for it.
   The results then have fifty decimals; lines longer than 70 characters are cut by `bc` with a backslash and continued, unless the environment variable `BC_LINE_LENGTH` is set to 0.
1. **Use another helper**: `python3 -i -q`, `sqlite3`, or `sort`.
   Find out which of them answer one line at a time, and which answer only when their input ends.

   `python3 -i -q` and `sqlite3` answer after each line.
   `sort` answers only when its input ends, by its nature.
   Many others (`sed`, `grep`, `tr`, `awk`) could answer line by line and do not when their output is a pipe, because the C library buffers their output by block; `sed -u`, `grep --line-buffered` and `stdbuf -oL` exist for this reason.

## Questions to answer

* How many pipe descriptors does `bc` have open if the child closes none of the four?

  **Answer:** Six: 0 and 1 after the `dup2()` calls, and the four that were inherited.
  It works at the start, and hangs at the end because of one of them.

* The parent closes `out` before it waits for the child.
  What happens if it waits first?

  **Answer:** `bc` does not end until its input is closed, and the parent is the one who has to close it.
  The parent waits for `bc`, and `bc` waits for the parent.

* `bc` answers each formula at once, even when its output is a pipe.
  Many programs do not.
  What do they do, and why?

  **Answer:** They buffer their output by block when it is not a terminal, to make fewer system calls: efficient for a pipeline that runs to the end, and fatal for a conversation, because the answer sits in the buffer of the other program, out of reach.

* What is the largest amount of data that a pipe can hold, and what happens to a `write()` when the pipe is full?

  **Answer:** 65,536 bytes by default on Linux, 16 pages.
  A `write()` to a full pipe blocks until a reader makes room, or fails with `EAGAIN` if the descriptor is non-blocking.

## Discussion points

* **The two programs have to agree on the format of the messages.**
  Here the format is "one line of request, one line of answer".
  Without it, neither side knows when to read and when to write.
* **Two processes can block each other.**
  When both have stopped, look at the system call that each one is blocked in.
* **A pipe end that is left open looks like a program that is still writing.**
* **`strace -p` and `/proc/<pid>/fd` on both processes** is the way to look at any two programs that have stopped talking.

## References

* `man 2 pipe`, `man 7 pipe`: the capacity of a pipe
* `man 3 fdopen`, `man 3 setvbuf`
* `man 1 bc`
* Lecture 10: *When an end closes*
