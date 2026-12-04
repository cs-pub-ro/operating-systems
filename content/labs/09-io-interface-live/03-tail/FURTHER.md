# Going Further: The Last Lines of a File

Optional.

## Things to try

1. **Use `pread()`** in `find_start()`: it reads at an offset passed as an argument and does not move the file pointer.
   Count the system calls again, and explain what happened to the `lseek()` in `main()`.
1. **Follow the file**, like `tail -f`: when the copy loop reaches the end, sleep for a second and read again instead of stopping.
   In another terminal, run `echo more >> numbers.txt`.
   Your program does not move the file pointer, but the next read still returns data.
1. **Write `head`**, which prints the first `lines` lines.
   It needs no seeking.
   The interesting part is when to stop, and how much of the file has been read by then.
1. **Handle a pipe**: when `lseek()` fails with `ESPIPE`, read the input forward to the end and keep the last `lines` lines.
   Work out how much memory that needs.

## Questions to answer

* `lseek(fd, 0, SEEK_END)` returned 38,888,896.
  Which bytes of the file did the kernel read from the disk to give that answer?
* At the end of a file, `read()` returns 0, not an error.
  Is the end of a file permanent?
* The program is given a file with a single line, one gigabyte long.
  How much does `./tail 1` read?
* Why does `find_start()` return an offset rather than a pointer into `block`?

## Discussion points

* **Moving the file pointer costs nothing.**
  A position is only a number.
  The cost of I/O comes from the bytes you read, not from the bytes you skip.
* **Each open file has a single file pointer.**
  When a helper function reads from the file, it changes where its caller will read next.
* **The end of a file is only where the file ends right now; the file can still grow.**

## References

* `man 2 pread`
* `man 1 tail`: `-f`, `-c`
* `man 1 head`
