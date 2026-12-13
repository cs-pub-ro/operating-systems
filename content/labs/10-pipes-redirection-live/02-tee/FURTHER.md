# Going Further: See the Output and Keep It

Optional.

## Things to try

1. **Add `-a`**, to append to the file and not empty it: `./tee -a build.log`.
   One flag of `open()` changes.
1. **Write to several files**: `./tee one.txt two.txt three.txt`.
   Keep the descriptors in an array.
1. **Go on when the reader leaves.**
   The real `tee` has `-p`, which keeps writing to the file after the standard output is closed.
   Ignore `SIGPIPE` with `signal(SIGPIPE, SIG_IGN)`, and decide what to do when `write()` fails with `EPIPE`.
1. **Count the system calls**: `strace -c ./tee out.txt < big-file > /dev/null`.
   Compare the number of `read` calls with the size of the file divided by `BLOCK_SIZE`.
   Then do the same with the input coming from a pipe: `cat big-file | strace -c ./tee out.txt > /dev/null`.

## Questions to answer

* `read()` returned 100 bytes when you asked for 4,096.
  Is this the end of the input?
* Why does `tee` write to the standard output before it writes to the file, and does the order matter?
* In `make 2>&1 | ./tee build.log`, what does `2>&1` do, and what would be missing from `build.log` without it?
* In `yes | ./tee out.txt | head -1`, how large is `out.txt`, and why is it not one line?

## Discussion points

* **A filter reads descriptor 0 and writes descriptor 1.**
  The shell decides what the two are connected to.
* **A pipe has two ends, and each end reports that the other one is gone.**
  The reader gets 0 from `read()`.
  The writer gets a signal, `SIGPIPE`.

## References

* `man 1 tee`
* `man 2 write`: the return value
* `man 7 pipe`
