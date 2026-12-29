# Going Further: The Database with a Read-Write Lock

With answers.

## Things to try

1. **Prefer the writers**, with a glibc extension: create the lock with an attribute set by `pthread_rwlockattr_setkind_np(&attr, PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP)`, and `#define _GNU_SOURCE` at the top of `db.c`.

   New readers then wait while a writer waits.
   On one run with 8 readers, a `PUT` waited 0.2 ms on average and 0.6 ms at most, against 17 ms and 90 ms with the default lock, and the readers were as fast: about 96,000 `GET` a second.
1. **`COMMIT` under the read lock**: take a second lock, a mutex for `COMMIT` only, then the read lock.

   The readers go on during a `COMMIT`; only `PUT` and `DELETE` wait.
   The mutex keeps two `COMMIT` commands from writing the temporary file together.
   Every thread that takes both locks takes them in the same order, the mutex first; two threads that take them in opposite orders can each wait for the other for ever.
1. **The `commit` mode of `db_bench`**: `./db_bench run 5000 8 2 50000 commit` sends a `COMMIT` every 500 ms, and prints how long each took.
   Compare it with the wait of a `PUT`, with each lock.

   A `COMMIT` waits for the readers, as a `PUT` does, then holds the write lock while it writes 1.8 MB and calls `fsync()`.
   On one run, a `COMMIT` took 9.7 ms on average with the default lock, and 2.9 ms with the writers preferred.
   The longest wait of a `GET` stayed under 5 ms in both.
1. **A short `GET`**: fill the database with 100 records instead of 50,000, and compare the two locks again.

   The difference is gone: on one run, about 329,000 `GET` a second with 8 readers, with either lock, and no wait for `PUT`.
   With 50,000 records, `find()` compares up to 50,000 ids, and the lock is held for most of the time of a request.
   With 100, the lock is held for a moment, and the time goes to the network.
   A read-write lock pays when the readers hold it long.

## Questions to answer

* Why does `GET` take a lock at all?

  **Answer:** A `PUT` can move the array with `realloc()` while a `GET` reads it, and a `DELETE` moves a record into another's place.
  The read lock keeps the writers out, not the other readers.

* With the default lock and 8 readers, why does a `PUT` wait so long?

  **Answer:** glibc's default read-write lock prefers readers: a reader gets the lock while other readers hold it, even if a writer waits.
  With 8 readers whose requests overlap, there is almost always a reader inside, and the writer waits for a gap.
  On one run, 116 of the 200 `PUT` commands planned in 2 seconds were answered.
  This is *starvation*.

* Why does the server with the mutex not get faster with more readers?

  **Answer:** It serves one `GET` at a time.
  4 readers get a little more than 1, because one client's request travels while another's is served: about 15,800 a second against 11,100, on one run.
  With 8, they spend the extra time waiting for the lock: 13,500.

* Can a thread that holds the read lock take the write lock, to change what it has read?

  **Answer:** No.
  It would wait for all the readers to leave, itself included.
  It releases the read lock, takes the write lock, and checks again what it read, which may have changed in between.

## Discussion points

* **A read-write lock trades the writers' wait for the readers' throughput.**
  Which one matters depends on the program.
* **Two locks are always taken in the same order.**

## References

* `man 3 pthread_rwlock_rdlock`, `man 3 pthread_rwlock_wrlock`
* `man 3 pthread_rwlockattr_setkind_np`
* Session 08, [`bonus-03-synchronized-db`](../../08-concurrency-full/bonus-03-synchronized-db)
