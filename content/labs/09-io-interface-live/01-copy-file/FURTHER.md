# Going Further: Copy a File

Optional.

## Things to try

1. **Copy the permissions as well**, so that `./my-ls` runs.
   `fstat()` reads them from one open file and `fchmod()` sets them on another; both take a file descriptor, and `fileno()` gives the one inside a `FILE`.
1. **Copy a file onto itself**: `./copy notes.txt notes.txt`, on a file you can afford to lose.
   Explain what you find, call by call.
1. **Take the library's buffer away** with `setvbuf(src, NULL, _IONBF, 0)`, and the same for `dst`, right after the two `fopen()` calls.
   Count the system calls with `BUFFER_SIZE` at 4,096, then at 1, on a file of one megabyte.
1. **Give the library a larger buffer** instead: 64 KiB for each stream, with `_IOFBF`.
   Predict the number of `read` calls for 16 MiB before you count them.
1. **Write the copy with `open()`, `read()` and `write()`**, and compare it with this one under `strace -c` for the same buffer size.

## Questions to answer

* `fread()` returned 100 when it was asked for 4,096.
  What do you know, and what do you still have to ask?
* What does `feof()` return right after `fopen()`, on an empty file?
* `fwrite()` returned the number it was given.
  Where are the bytes?
* Why is the destination opened after the source and not before?

## Discussion points

* **A copy is correct for every file or it is not a copy.**
  Text files are the easy case, and the one that hides the mistakes.
* **Success is reported at the end.**
  Every call up to the last `fclose()` can be the one that fails.
* **Buffer size is two questions.**
  How many function calls, and how many system calls; the library answers the second for you.

## References

* `man 3 setvbuf`
* `man 2 fchmod`, `man 3 fileno`
* `man 1 cp`: `-p`, and what else a copy can preserve
