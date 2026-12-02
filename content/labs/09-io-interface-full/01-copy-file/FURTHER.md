# Going Further: Copy a File

With answers.

## Things to try

1. **Copy the permissions as well.**

   ```C
   struct stat st;

   if (fstat(fileno(src), &st) < 0 || fchmod(fileno(dst), st.st_mode) < 0) {
   	perror("permissions");
   	goto fail_dst;
   }
   ```

   Right after the destination is opened, with `<sys/stat.h>` included.
   `./my-ls` then runs.
   The owner and the dates are still those of a new file; `cp -p` copies them too, and only root may give a file away to another owner.
1. **Copy a file onto itself.**

   ```text
   copied 0 bytes
   ```

   The file is empty afterwards.
   The source was opened first and nothing was read from it; then `fopen(..., "w")` on the same name emptied the file; then the first `fread()` found the end at once.
   Nothing failed, so nothing was reported.
   `cp` refuses: *'notes.txt' and 'notes.txt' are the same file*.
   How it knows is `bonus-02-tr-in-place`.
1. **Take the library's buffer away.**

   With `BUFFER_SIZE` at 4,096 nothing changes: 258 reads for a megabyte, as before, because each `fread()` asked for a whole block anyway.
   With `BUFFER_SIZE` at 1 it is 1,048,578 reads and 1,048,577 writes, and 0.29 s for one megabyte, against a few milliseconds.
   An unbuffered stream turns every call into a system call, and this is the cost the buffer was hiding.
1. **Give the library a larger buffer.**

   ```C
   static char in_buf[1 << 16], out_buf[1 << 16];

   setvbuf(src, in_buf, _IOFBF, sizeof(in_buf));
   setvbuf(dst, out_buf, _IOFBF, sizeof(out_buf));
   ```

   16 MiB / 64 KiB is 256: 258 reads and 257 writes, whatever `BUFFER_SIZE` is.
1. **Write the copy with `open()`, `read()` and `write()`.**

   With a buffer of 4,096 the counts are the same as for the stdio version, 4,098 and 4,097: the library was doing exactly this.
   The difference shows with a small buffer, where the library saves the program and nothing saves the system-call version.

## Questions to answer

* **`fread()` returned 100 when it was asked for 4,096.
  What do you know?**
  That 100 bytes are in the buffer and should be written.
  Not why there were no more: the end of the file or an error, and `ferror()` says which, after the 100 bytes are dealt with.
* **What does `feof()` return right after `fopen()`, on an empty file?**
  False.
  It reports that a read has hit the end, and no read has happened yet.
* **`fwrite()` returned the number it was given.
  Where are the bytes?**
  In the buffer of the stream, in the process, unless that buffer filled and was sent on.
  If the program is killed now, they are lost.
* **Why is the destination opened after the source?**
  Because opening it destroys what it held.
  With a source that does not exist, the other order leaves the user with an empty destination and an error message.

## Discussion points

* **A copy is correct for every file or it is not a copy.**
  Text files are the easy case, and the one that hides the mistakes.
* **Success is reported at the end.**
  Every call up to the last `fclose()` can be the one that fails.
* **Buffer size is two questions.**
  How many function calls, and how many system calls; the library answers the second for you.
* **A file is more than its bytes.**
  Permissions, owner and dates are in the inode, and a copy decides which of them to carry over.

## References

* `man 3 setvbuf`
* `man 2 fchmod`, `man 3 fileno`
* `man 1 cp`: `-p`, and what else a copy can preserve
