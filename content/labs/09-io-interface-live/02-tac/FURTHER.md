# Going Further: The Lines of a File, Last to First

Optional.

## Things to try

1. **Map the file instead of reading it**, as the third program in the first demo did: use `open()`, `fstat()` to get the size, and `mmap()` to read the file.
   The walk through the buffer stays the same.
   Count the system calls, and compare the running times on the large file.
1. **Make it work on a pipe.**
   When the seek fails with `ESPIPE`, read the input until it ends, into a buffer that you grow with `realloc()`.
   After that, `seq 1 10 | ./tac /dev/stdin` should print the numbers from 10 down to 1.
1. **Compare the writes to a terminal and to a file**: run `strace -c -e trace=write ./tac numbers.txt`, then the same command with `> out.txt` at the end.
   The program is the same, but the number of `write` calls is different.
1. **Reverse a file that does not fit in memory**, on paper only: which calls would you use, and in what order?
   The next exercise solves half of this problem.

## Questions to answer

* After `fread()` has read the whole file, where is the file pointer, and what does another `fread()` call return?
* Why does this program need the file size before it reads, when the copy program in the first exercise did not?
* The file grows by one line between your `ftell()` and your `fread()`.
  What does your program print?
* Why can you seek in a file on disk but not in a pipe?

## Discussion points

* **In the C library, the size of a file is the position of its end.**
  The library has no other way to report the size.
* **Reading the whole file into memory is a design choice.**
  It gives the simplest program, but the amount of memory it needs depends on the size of the input.
* **Some inputs are seekable and some are not**, and a program that takes a file name will receive both kinds.

## References

* `man 3 fseek`: the error `ESPIPE`
* `man 2 mmap`, `man 2 fstat`
* `man 3 setvbuf`: when `stdout` is line buffered
