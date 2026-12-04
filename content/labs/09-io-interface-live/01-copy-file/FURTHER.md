# Going Further: Copy a File

Optional.

## Things to try

1. **Copy the permissions as well**, so that `./my-ls` runs.
   `fstat()` reads them from one open file and `fchmod()` sets them on another.
   Both take a file descriptor, and `fileno()` returns the descriptor behind a `FILE`.
1. **Copy a file onto itself** with `./copy notes.txt notes.txt`, using a file you can afford to lose.
   Explain the result, one call at a time.
1. **Turn off the library's buffering** with `setvbuf(src, NULL, _IONBF, 0)`, and do the same for `dst`, right after the two `fopen()` calls.
   On a file of one megabyte, count the system calls with `BUFFER_SIZE` set to 4,096, then to 1.
1. **Give the library a larger buffer** instead: 64 KiB for each stream, with `_IOFBF`.
   Before you count, predict the number of `read` calls for a 16 MiB file.
1. **Write the copy with `open()`, `read()` and `write()`**, and compare it with this one under `strace -c` for the same buffer size.

## Questions to answer

* `fread()` returned 100 when it was asked for 4,096.
  What does that tell you, and what do you still need to check?
* On an empty file, what does `feof()` return right after `fopen()`?
* `fwrite()` returned the full count you passed to it.
  Where are the bytes now?
* Why is the destination opened after the source and not before?

## Discussion points

* **A copy program has to work for every file.**
  Text files are the easy case, and testing only on them hides mistakes.
* **You only know the copy succeeded after the last call.**
  Any call, up to and including the last `fclose()`, can fail.
* **Buffer size affects two counts: function calls and system calls.**
  Your buffer decides the number of `fread()` and `fwrite()` calls; the library decides the number of system calls.

## References

* `man 3 setvbuf`
* `man 2 fchmod`, `man 3 fileno`
* `man 1 cp`: `-p`, and the other attributes a copy can preserve
