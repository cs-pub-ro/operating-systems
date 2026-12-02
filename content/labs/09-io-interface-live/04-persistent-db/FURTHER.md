# Going Further: A Database That Is Still There Tomorrow

Optional.

## Things to try

1. **Read more than one record per call** in `db_find()`: an array of 128 records, filled by one `read()`, searched in memory.
   Time it, and count the system calls again.
1. **Use `pread()` and `pwrite()`**, which take the offset as an argument and do not touch the file pointer.
   Then decide again what `db_find()` needs the lock for, and hold it only that long.
1. **Call `fsync()` after every add**, inside `db_add()`, with the database file on a real disk and not in `/tmp`.
   Time it, and work out what one `fsync()` costs.
1. **Run two copies of the program at once** on one database file, each with two of the command files: `./db data.db commands-1.txt commands-2.txt & ./db data.db commands-3.txt commands-4.txt`.
   Check the file, and explain the number of records in it.
1. **Open the file with `O_APPEND`**, take the `lseek()` out of `db_add()`, and repeat the previous experiment.

## Questions to answer

* The program is killed between the `write()` of a record and the `count++`.
  What does the next run find?
* The program is killed in the middle of a `write()`, after 20 of the 36 bytes.
  What does the next run find, and what does your `db_open()` say?
* Would this file be read correctly by the same program on a machine with another processor?
* What would it take to delete a record?

## Discussion points

* **Persistence is a file format.**
  Once a file exists, the layout of `struct record` is a promise to every later version of the program.
* **"Written" has several meanings.**
  In the process's buffer, in the kernel's memory, on the disk: the lecture measured the difference, and `fsync()` is how a program chooses.
* **A mutex is for threads.**
  Two processes share the file and not the mutex.

## References

* `man 2 pread`
* `man 2 fsync`
* `man 2 open`: `O_APPEND`
* `man 2 flock`
