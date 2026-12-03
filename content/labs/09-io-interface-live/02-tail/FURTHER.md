# Going Further: The Last Lines of a File

Optional.

## Things to try

1. **Use `pread()` instead of `lseek()` and `read()`.**
   `pread(fd, buf, count, offset)` reads at the given offset and does not change the offset of the file.
   Rewrite `find_start()` with it, and count the system calls with `strace -c` before and after.
1. **Use less memory for a pipe.**
   `tail_stream()` keeps the whole input in memory, and `seq 1 100000000 | ./my_tail` uses close to a gigabyte for it.
   Keep only the data that can still be part of the last N lines: a ring of N lines, or a buffer from which you drop everything before the N-th newline from the end as you read.
1. **Add `-c N`**, which prints the last N bytes.
   On a file that can be seeked, it needs one `lseek()`; on a pipe, it needs a ring buffer of N bytes.
1. **Add `-f`**, which keeps printing the data appended to the file after its end, as `tail -f` does for a log.
   Append to the file from another terminal with `echo more >> log.txt` and check that the line appears.
   How does your program find out that there is more to read?
1. **Time it** against `tail` on a file of a few gigabytes, with `-n 10` and `-n 1000000`.
   Then time both on the same file read through `cat`.

## Questions to answer

* Why is the newline at the end of the file not counted, and what goes wrong if it is?
* `./my_tail < big.txt` can be seeked, and `cat big.txt | ./my_tail` cannot.
  The data is the same; what is different about descriptor 0 in the two cases?
* What does `lseek()` return on `/dev/null`, and on a terminal?
  What does that tell you about which inputs have a size?
* Some files under `/proc` refuse `lseek()` to their end, although they are not pipes.
  Why does the kernel not know the size of `/proc/self/status`?

## References

* `man 2 lseek`, `man 2 pread`
* `man 1 tail`
