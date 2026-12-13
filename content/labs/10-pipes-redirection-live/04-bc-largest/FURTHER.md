# Going Further: Talk to a Calculator

Optional.

## Things to try

1. **Send everything first.**
   Write all the formulas, close `out`, and only then read all the results.
   It works for eight formulas.
1. **Make it block.**
   Keep the "send everything first" version, and send the same formula 20,000 times.
   The program stops and never ends.
   Use `ls -l /proc/<pid>/fd` and `strace -p <pid>` on both processes to see which call each one is in.
1. **Add a formula with a mistake**, such as `"2 +* 3"`, to the array of the original program.
   See where the message of `bc` goes, and what your program waits for.
1. **Ask for more digits**: send `scale=50` as the first line.
   This line has no result, so your program must not wait for one.
1. **Use another helper**: `python3 -i -q`, `sqlite3`, or `sort`.
   Find out which of them answer one line at a time, and which answer only when their input ends.

## Questions to answer

* How many pipe descriptors does `bc` have open if the child closes none of the four?
* The parent closes `out` before it waits for the child.
  What happens if it waits first?
* `bc` answers each formula at once, even when its output is a pipe.
  Many programs do not.
  What do they do, and why?
* What is the largest amount of data that a pipe can hold, and what happens to a `write()` when the pipe is full?

## Discussion points

* **The two programs have to agree on the format of the messages.**
  Here the format is "one line of request, one line of answer".
  Without it, neither side knows when to read and when to write.
* **Two processes can block each other.**
  When both have stopped, look at the system call that each one is blocked in.
* **A pipe end that is left open looks like a program that is still writing.**

## References

* `man 2 pipe`, `man 7 pipe`: the capacity of a pipe
* `man 3 fdopen`, `man 3 setvbuf`
* `man 1 bc`
* Lecture 10: *When an end closes*
