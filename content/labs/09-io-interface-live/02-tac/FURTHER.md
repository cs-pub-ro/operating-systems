# Going Further: The Lines of a File, Last to First

Optional.

## Things to try

1. **Map the file instead of reading it**, as the third program of the first demo did: `open()`, `fstat()` for the size, `mmap()` for reading.
   The walk does not change.
   Count the system calls, and compare the times on the large file.
1. **Make it work on a pipe.**
   When the seek fails with `ESPIPE`, read the input to its end instead, into a buffer that grows with `realloc()`.
   `seq 1 10 | ./tac /dev/stdin` should then print 10 down to 1.
1. **Look at the writes on a terminal and on a file**: `strace -c -e trace=write ./tac numbers.txt`, then the same with `> out.txt` at the end.
   The program is the same; the number of `write` calls is not.
1. **Reverse a file that does not fit in memory**, on paper: which calls would you use, and in what order?
   The next exercise is half of the answer.

## Questions to answer

* After `fread()` has read the whole file, where is the file pointer, and what does one more `fread()` return?
* Why does the program need the size before it reads, when the copy of the first exercise did not?
* The file grows by one line between your `ftell()` and your `fread()`.
  What does your program print?
* Why can a file on a disk be seeked and a pipe not?

## Discussion points

* **The size of a file is a position.**
  The C library has no other way to say it.
* **Whole-file-in-memory is a decision.**
  It is the simplest program, and it has a limit that the input sets, not the programmer.
* **Seekable and not seekable are two kinds of input**, and a program that takes a file name will be given both.

## References

* `man 3 fseek`: the error `ESPIPE`
* `man 2 mmap`, `man 2 fstat`
* `man 3 setvbuf`: when `stdout` is line buffered
