# Going Further: The Last Lines of a File

Optional.

## Things to try

1. **Use `pread()`** in `find_start()`: it reads at an offset given as an argument, and leaves the file pointer alone.
   Count the system calls again, and say what happened to the `lseek()` in `main()`.
1. **Follow the file**, like `tail -f`: when the copy loop reaches the end, do not stop; sleep for a second and read again.
   In another terminal, `echo more >> numbers.txt`.
   Nothing in your program changes position, and yet there is something to read.
1. **Write `head`**: the first `lines` lines.
   No seeking is needed; the interesting part is stopping, and how much of the file was read by then.
1. **Handle a pipe**: when `lseek()` fails with `ESPIPE`, read the input forward to its end and remember the last `lines` lines.
   Decide how much memory that takes.

## Questions to answer

* `lseek(fd, 0, SEEK_END)` returned 38,888,896.
  Which bytes of the file has the kernel read from the disk for that answer?
* `read()` at the end of a file returns 0, not an error.
  Is the end of a file permanent?
* The program was given a file of one line, a gigabyte long.
  How much does `./tail 1` read?
* Why does `find_start()` return an offset rather than a pointer into `block`?

## Discussion points

* **A position is a number, and moving to it is free.**
  The cost of I/O is in the bytes that are read, not in the bytes that are skipped.
* **One file pointer per open file.**
  A helper that reads has changed where its caller will read next.
* **The end of a file is where it ends now.**

## References

* `man 2 pread`
* `man 1 tail`: `-f`, `-c`
* `man 1 head`
