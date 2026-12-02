# Going Further: The Last Lines of a File

With answers.

## Things to try

1. **Use `pread()`.**

   ```C
   if (pread(fd, block, len, pos) != len) {
   	perror("pread");
   	return -1;
   }
   ```

   One call in the place of two, so the trace loses an `lseek()` for every block.
   The file pointer is no longer moved by the search: it is where `lseek(fd, 0, SEEK_END)` left it, at the end.
   The `lseek()` in `main()` is still needed, for that reason now, unless the copy loop also uses `pread()` and keeps its own offset.
   A function that reads with `pread()` has no effect on its caller, which is the reason to prefer it in a helper, and the only safe way for several threads to read one descriptor.
1. **Follow the file.**

   ```C
   for (;;) {
   	while ((n = read(fd, block, BLOCK_SIZE)) > 0) {
   		if (write_all(STDOUT_FILENO, block, n) < 0)
   			goto fail_fd;
   	}
   	if (n < 0)
   		goto fail_fd;
   	sleep(1);
   }
   ```

   `read()` returned 0 because the file pointer was at the end of the file.
   The other program then made the file longer; the pointer is where it was, the end is not, and the next `read()` returns the new bytes.
   The loop ends with Ctrl+C.
   `tail -f` does not sleep and poll on Linux: it asks the kernel to be told when the file changes, with `inotify`.
1. **Write `head`.**

   Read a block, count newlines in it, write up to and including the `lines`-th newline, and stop.
   For 3 lines of the 39 MB file that is one read of 4,096 bytes.
   The file pointer is left at the end of the block, not at the end of the third line; with a pipe as input that matters, because the bytes read and not printed are lost to whoever reads the pipe next.
1. **Handle a pipe.**

   Keep the last `lines` lines in a circular array of strings, replacing the oldest with each new line; at the end of the input, print them starting from the oldest.
   The memory is `lines` times the longest line, and the whole input is read, because there is no other way to find the end of a pipe.

## Questions to answer

* **`lseek(fd, 0, SEEK_END)` returned 38,888,896.
  Which bytes of the file were read from the disk for that?**
  None.
  The size is in the inode, which the kernel has in memory since the `open()`.
* **Is the end of a file permanent?**
  No.
  0 means "nothing more at this moment"; a file can grow, and the same descriptor then reads further.
  For a pipe it is permanent: 0 means every writer has closed its end.
* **A file of one line, a gigabyte long.
  How much does `./tail 1` read?**
  All of it, backwards, a block at a time, looking for a newline that is not there, and then all of it again to print it.
  The method is fast when lines are short next to the file, which is what logs are like.
* **Why does `find_start()` return an offset rather than a pointer into `block`?**
  The block is a local array and is gone when the function returns; and the answer is a place in the file, which the caller needs for `lseek()`.

## Discussion points

* **A position is a number, and moving to it is free.**
  The cost of I/O is in the bytes that are read, not in the bytes that are skipped.
* **One file pointer per open file.**
  A helper that reads has changed where its caller will read next.
* **The end of a file is where it ends now.**
* **A tool that takes a file name has two implementations inside**, one for inputs that can be seeked and one for those that cannot.

## References

* `man 2 pread`
* `man 1 tail`: `-f`, `-c`
* `man 1 head`
* `man 7 inotify`
