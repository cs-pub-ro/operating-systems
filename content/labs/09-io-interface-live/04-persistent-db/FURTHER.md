# Going Further: A Database That Is Still There Tomorrow

Optional.

## Things to try

1. **Read more than one record per call** in `db_find()`: fill an array of 128 records with one `read()`, then search it in memory.
   Time it, and count the system calls again.
1. **Use `pread()` and `pwrite()`**, which take the offset as an argument and do not change the file pointer.
   Then reconsider what `db_find()` needs the lock for, and hold it only for that long.
1. **Call `fsync()` after every add**, inside `db_add()`, with the database file on a real disk and not in `/tmp`.
   Time it, and calculate what one `fsync()` costs.
1. **Run two instances of the program at the same time** on one database file, each with two of the command files: `./db data.db commands-1.txt commands-2.txt & ./db data.db commands-3.txt commands-4.txt`.
   Check the file, and explain the number of records in it.
1. **Open the file with `O_APPEND`**, remove the `lseek()` from `db_add()`, and repeat the previous experiment.

## Questions to answer

* The program is killed between the `write()` of a record and the `count++`.
  What does the next run find?
* The program is killed in the middle of a `write()`, after 20 of the 36 bytes.
  What does the next run find, and what does your `db_open()` report?
* Would the same program, running on a machine with a different processor, read this file correctly?
* What would you need to do to delete a record?

## Discussion points

* **Storing data in a file defines a file format.**
  Once a file exists, every later version of the program has to read it with the same layout of `struct record`.
* **"Written" can mean several things.**
  The data can be in the process's buffer, in the kernel's memory, or on the disk.
  The lecture measured the difference, and a program calls `fsync()` when it needs the data to be on the disk.
* **A mutex only synchronizes threads.**
  Two processes share the file, but not the mutex.

## References

* `man 2 pread`
* `man 2 fsync`
* `man 2 open`: `O_APPEND`
* `man 2 flock`
