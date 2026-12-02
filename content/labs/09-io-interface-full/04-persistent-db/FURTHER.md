# Going Further: A Database That Is Still There Tomorrow

With answers.

## Things to try

1. **Read more than one record per call.**

   ```C
   struct record batch[BATCH];
   size_t i, j, n;

   for (i = 0; i < db->count && rc != 0; i += n) {
   	n = db->count - i < BATCH ? db->count - i : BATCH;
   	if (read(db->fd, batch, n * sizeof(batch[0])) !=
   	    (ssize_t) (n * sizeof(batch[0])))
   		goto out;
   	for (j = 0; j < n; j++) {
   		if (batch[j].id == id) {
   			*out = batch[j];
   			rc = 0;
   			break;
   		}
   	}
   }
   ```

   With `BATCH` at 128, 0.005 s against 0.17 s, and the 1.2 million reads become about ten thousand.
   With session 07's larger command files, 5,000 adds and finds each, it is 0.19 s against a quarter of a minute.
   The work in memory is the same; what changed is how often the kernel is entered, as in the first demo.
1. **Use `pread()` and `pwrite()`.**

   ```C
   pthread_mutex_lock(&db->lock);
   count = db->count;
   pthread_mutex_unlock(&db->lock);

   for (i = 0; i < count; i++) {
   	if (pread(db->fd, &record, sizeof(record), i * sizeof(record)) !=
   	    sizeof(record))
   		break;
   	...
   }
   ```

   Nobody moves the file pointer any more, so the finds do not have to exclude each other, or the adds; the lock is held for one assignment.
   0.07 s, and every find successful.
   `db_add()` keeps its lock around `pwrite()` and `count++`: two adds must not compute the same offset.
   A find that copied `count` just before an add does not see that record, which is correct: it was not there when the find started.
   This is safe only because a record, once written, never changes or moves.
1. **Call `fsync()` after every add.**

   10.3 s for 2,000 adds, on an NVMe disk with ext4, against 0.17 s: five milliseconds for each `fsync()`.
   In `/tmp`, when it is a file system kept in memory, `fsync()` has nothing to wait for and the time does not change.
   This is the price of "it is on the disk", and the reason real databases collect several changes and sync them together.
1. **Run two copies of the program at once.**

   ```text
   file:     36000 bytes, 1000 records of 36 bytes and 0 bytes over
   ```

   A thousand records where two thousand were added.
   Each process has its own `count`, starting at 0, and its own mutex.
   Both write their first record at offset 0, their second at 36, and so on, each over the other's.
   The mutex protects the threads of one process from each other, and is not even visible to the other process.
1. **Open the file with `O_APPEND`.**

   ```text
   in file:  2000 records, id sum 5000499000
   ```

   With `O_APPEND` the kernel puts every `write()` at the end of the file as it is at that moment, and does the two steps as one, for all processes.
   No record is lost.
   The finds are another matter: 413 and 541 of 1,000 were successful, because each process still trusts its own `count`, which knows nothing of the other's records, and so stops searching too early.
   The writes are safe and the program is not; for that, the processes need a lock they both can see, such as `flock()` on the file.

## Questions to answer

* **Killed between the `write()` and the `count++`.
  What does the next run find?**
  The record.
  `count` is not stored anywhere; it is worked out from the size of the file, and the file has the record.
  Keeping the count only in memory makes this crash harmless.
* **Killed in the middle of a `write()`, after 20 of 36 bytes.**
  A file whose size is not a multiple of 36.
  The reference `db_open()` refuses it and says how many bytes there are.
  A kinder program would ignore the last, incomplete record, or cut it off with `ftruncate()`.
* **Would the file be read correctly on a machine with another processor?**
  Not necessarily.
  The id is four bytes in the byte order of the machine that wrote it, and the size and padding of a struct are the compiler's choice.
  A portable format states the size and the byte order of every field, and converts.
* **What would it take to delete a record?**
  The records after it cannot be moved up cheaply.
  The usual answers are to mark it as deleted, with a reserved id or a flag in the record, and skip it when searching; or to copy the last record over it and shorten the file by one record with `ftruncate()`, which changes the order.

## Discussion points

* **Persistence is a file format.**
  Once a file exists, the layout of `struct record` is a promise to every later version of the program.
* **"Written" has several meanings.**
  In the process's buffer, in the kernel's memory, on the disk: the lecture measured the difference, and `fsync()` is how a program chooses.
* **A mutex is for threads.**
  Two processes share the file and not the mutex.
* **State in the kernel is still state.**
  The file pointer is not a variable of the program, and it is shared all the same.

## References

* `man 2 pread`
* `man 2 fsync`
* `man 2 open`: `O_APPEND`
* `man 2 flock`
