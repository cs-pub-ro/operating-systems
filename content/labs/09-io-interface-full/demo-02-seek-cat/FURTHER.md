# Going Further: A `cat` That Starts in the Middle

With answers.

## Things to try

1. **Count from the end**: a negative offset means that many bytes before the end, `./seek_cat big.txt -100`, as `tail -c 100` does.

   The program needs one `lseek(fd, offset, SEEK_END)` with the negative number.
   If the file has fewer bytes than requested, the call fails with `EINVAL`, because the position would be before the start; the program should then start at 0, as `tail` does.
1. **Use `pread()`** instead of the `lseek()` and the loop.

   `pread(fd, buf, count, offset)` reads at the offset it is given and does not change the offset of the file; the loop then adds the bytes read to its own offset variable.
   The last `lseek(fd, 0, SEEK_CUR)` now reports the size of the file, whatever offset was requested: the `lseek()` to the end was the last call to change the offset, and `pread()` did not change it.
   Threads that share a descriptor use `pread()`, so that one thread's reads do not move the offset used by another.
1. **Create a hole.**

   Open a file for writing, `lseek()` to 1,000,000,000, and write one byte.
   `ls -l` reports a gigabyte, `du -h` reports a few kilobytes, and `./seek_cat file 0 | head -c 20 | xxd` shows zeros: the bytes that were never written read as 0 and take no space on the disk.
1. **Read the offset of another process** in `/proc`.

   Start `less big.txt` and scroll a few pages.
   In another terminal, find the descriptor of the file with `ls -l /proc/$(pgrep -n less)/fd`, then print its entry under `fdinfo/` with `cat`: the `pos:` line is the offset, and it increases as `less` reads further into the file.
1. **Share the offset with a child.**

   Open a file, call `fork()`, read 4 bytes in the child, wait for it, then read 4 bytes in the parent: the parent gets bytes 4 to 7.
   With two `open()` calls instead, the parent gets bytes 0 to 3.

## Questions to answer

* **`read()` has no offset argument. How does a second `read()` know where the first one stopped?**
  The kernel advanced the offset of the open file by the number of bytes the first call returned, and the second call reads from there.
* **Why is `lseek()` past the end of the file not an error?**
  Because writing there is a valid way to make a file larger, with a hole in it.
  A read at that offset returns the end of the file.
* **On a pipe, `lseek()` fails. Why can a pipe not have an offset?**
  An offset is a position in data that is stored and can be read again.
  The bytes read from a pipe are removed from it, and the bytes still to come have not been written yet.
* **Two processes have the same file open. When does a read by one move the other's offset?**
  When they use the same open file description: one process inherited the descriptor from the other through `fork()`, or got it with `dup()`.
  Two `open()` calls, by the same process or by two processes, create two open file descriptions with two offsets.
* **What does `lseek(fd, 0, SEEK_CUR)` cost?**
  One system call; it changes nothing.
  It is the only way to get the current offset of a descriptor.

## Discussion points

* **The size belongs to the file, and the offset belongs to the open file description.**
  Every process that opens the file sees the same size, and each `open()` has its own position in it.
* **A program that reads sequentially never needs the offset.**
  The kernel keeps track of it, which is also why the same `cat` works on a pipe and on a file.
* **A program cannot seek an input that has no offset.**
  It must handle that case some other way: refuse the input, as `seek_cat` does, or read and discard the bytes, as the next exercises do.

## References

* `man 2 lseek`, `man 2 pread`
* `man 5 proc`, `/proc/pid/fdinfo/`
* `man 1 du`, `man 1 ls`
