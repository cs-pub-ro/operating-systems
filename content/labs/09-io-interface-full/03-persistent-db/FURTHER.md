# Going Further: A Database That Survives the Program

With answers.

## Things to try

1. **Write the array as it is.**

   `write_all(fd, db->records, db->count * sizeof(struct record))` stores the three records of `input.txt` in 108 bytes, 36 per record: a 4-byte `int` and the whole 32-byte `name` array, with no header.

   ```text
   00000000: 0100 0000 616c 6963 6500 0000 0000 0000  ....alice.......
   00000010: 0000 0000 0000 0000 0000 0000 0000 0000  ................
   00000020: 0000 0000 0300 0000 6361 726f 6c00 0000  ........carol...
   ```

   The bytes after the `'\0'` of a name are zeros only because `db_add()` copies the name with `strncpy()`, which fills the rest of the array with zeros.
   With `strcpy()`, they would be whatever the memory held before, for example the end of a longer name that was deleted, and the file would contain data the user removed.
   If `NAME_LEN` changes, every record moves; the new program reads the old file incorrectly, and nothing in the file shows the problem, because it has no magic and no version.
   A `struct` with fields of different sizes also contains padding, which depends on the compiler and the architecture.
   The layout of the data in memory is not a file format.
1. **Count the system calls of a commit.**

   For 10,000 records, `strace -c` counts 30,005 `write()` calls: 3 for the header, 3 per record, and the 2 messages on standard error.
   The file is 158,906 bytes.
   If the program first builds the whole file in one buffer in memory, it writes it with one `write_all()`, usually one `write()`: the format stays the same, and only the number of calls into the kernel changes.
1. **Commit through a stream.**

   Open the file with `fopen(tmp_path, "wb")`, write the fields with `fwrite()`, then call, in this order: `fflush(f)`, which moves the bytes from the stream's buffer into the kernel; `fsync(fileno(f))`, which moves them to the disk; `fclose(f)`, with its result checked; and `rename()`.
   An `fsync()` before the `fflush()` writes to the disk a file that does not yet contain the last bytes, which are still in the program's memory.
   The number of writes drops to 39, of 4,096 bytes each, and `db_write()` changes only in the calls it makes.
1. **Kill a commit in the middle.**

   With a `sleep(5)` before the `fsync()`, and the program killed with `kill -9` during the sleep, `db.bin` is the previous commit, 50 bytes, `db.bin.tmp` is the new one, 61 bytes, and the next start loads the previous commit.
   A version that writes directly into `db.bin` with `O_TRUNC`, killed the same way, leaves a file that ends at the last `write()`.
   `db_load()` refuses that file, the program does not start, and both commits are lost.

   `kill -9` stops the process, not the machine: every byte that `write()` accepted is in the page cache and reaches the disk anyway.
   `fsync()` protects against a power failure or a kernel crash, which lose the page cache; you can test this in a virtual machine by turning it off in the middle of a commit.
1. **Store the integers in a fixed byte order.**

   For each integer, write `buf[0] = v & 0xff; buf[1] = (v >> 8) & 0xff; buf[2] = (v >> 16) & 0xff; buf[3] = v >> 24;`, and do the reverse when loading.
   The file is then the same on every machine.
   A big-endian machine, such as IBM Z (`s390x`), SPARC and some PowerPC systems, reads the current format incorrectly: it reads a count of 3, stored as `03 00 00 00`, as 50,331,648.
1. **Commit from several threads.**

   In `bonus-synchronized-db` of session 07, every change to the array is made while holding one mutex.
   A commit needs a consistent copy of the records, so it must at least read them while holding the lock.
   Holding the lock for the whole commit is the simplest solution, but it blocks every other thread during the `fsync()`, a millisecond or more.
   A better solution is to write the records into a buffer in memory while holding the lock, release the lock, then write the buffer, call `fsync()` and call `rename()`.
   Two commits running at the same time would both write `db.bin.tmp`, so they need a separate lock, or a different temporary name each, from `mkstemp()`.

## Questions to answer

* **What would go wrong with a text format, one record per line, if a name could contain any byte?**
  A name that contains a space would be read as two fields, and a name that contains a newline as two records.
  The format would need quoting or escaping, and a reader that removes it.
  Here, `scanf("%31s")` prevents spaces in names, but a format that is correct only because of what the current input parser accepts fails as soon as the parser changes.
* **`write()` returned without an error for every byte. Name two ways in which the bytes can still fail to reach the disk.**
  The machine loses power, or the kernel crashes, before the kernel writes the page cache to the disk: the bytes were only in memory.
  The write to the disk fails, because of a disk error or because the disk is found to be full later, for instance on a network file system or with delayed allocation.
  The kernel reports that error to the next call of `fsync()` or `close()`, and the error is lost if neither is called.
* **Is the rename on the disk when `rename()` returns? What would make sure that it is?**
  No: the change to the directory is in memory, like the bytes of a file after `write()`.
  An `fsync()` on the directory writes it to the disk: `open(".", O_RDONLY)`, `fsync()`, `close()`.
  Without it, a crash right after the commit can restore the previous `db.bin`, which is complete and consistent, but older.
* **Why is the temporary file in the same directory as `db.bin`, and not in `/tmp`?**
  `rename()` works only within one file system, and fails with `EXDEV` between two; `/tmp` is often a separate file system, a `tmpfs` in memory.
  A copy between file systems is not done in one step, so the commit would lose its main property.
* **Why does `db_load()` refuse a file with bytes after the last record, instead of ignoring them?**
  Extra bytes show that the file is not exactly what a commit wrote: a damaged count, a file written by a later version with more data, or a different file that starts with `SODB`.
  Ignoring them hides the damage, and the next commit deletes whatever data they held.

## References

* `man 3 strncpy`, the padding
* `man 3 fflush`, `man 3 fileno`
* `man 2 fsync`, the paragraph on the directory
* `man 2 rename`, `EXDEV`
* `man 3 mkstemp`
* `man 3 endian`
