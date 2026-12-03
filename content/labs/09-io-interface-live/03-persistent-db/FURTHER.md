# Going Further: A Database That Survives the Program

Optional.

## Things to try

1. **Write the array as it is.**
   `write(fd, db->records, db->count * sizeof(struct record))` stores the database with one call.
   Do it, dump the file, and compare its size and its bytes with the format of the exercise.
   What do the bytes of a name after its `'\0'` contain, and what would happen to such a file if `NAME_LEN` changed?
1. **Count the system calls of a commit** with `strace -c`, for a database of 10,000 records (a loop in the shell can generate the commands).
   Then build the whole file in one buffer in memory, write it with one `write_all()`, and count again.
1. **Commit through a stream**: `fopen()`, `fwrite()`, `fclose()`.
   Where are the bytes kept now, and which calls must be made, in which order, before `fsync()` has any effect?
1. **Kill a commit in the middle.**
   Put a `sleep(5)` between the `fsync()` and the `rename()`, commit, and kill the program from another terminal.
   What is on the disk, and what does the next start load?
   Then do the same with a version that writes directly into `db.bin`.
1. **Store the integers in a fixed byte order**, little-endian, one byte at a time, so that a file written on one machine can be read on any other.
   Which machines would read the current format incorrectly?
1. **Commit from several threads.**
   Start from `bonus-synchronized-db` of session 07, where several threads change the database under a mutex, and add `commit` there.
   Decide what the lock has to cover: the writing of the file, or only a copy of the records made while holding the lock.

## Questions to answer

* The format stores the length of every name.
  A text format, one record per line, `id name`, would be easier to read: what would go wrong with it if a name could contain any byte?
* `write()` returned without an error for every byte.
  Name two ways in which the bytes can still fail to reach the disk.
* `rename()` replaces `db.bin` in one step.
  Is the rename itself on the disk when `rename()` returns?
  What would make sure that it is?
* Why is the temporary file in the same directory as `db.bin`, and not in `/tmp`?
* `db_load()` refuses a file with bytes after the last record.
  Why not ignore them?

## References

* `man 2 write`, `man 2 fsync`, `man 2 rename`, `man 2 unlink`
* `man 3 fwrite`, `man 3 fflush`
