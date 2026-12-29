# Going Further: The Database with a Read-Write Lock

Optional.

## Things to try

1. **Prefer the writers**, with a glibc extension: create the lock with an attribute set by `pthread_rwlockattr_setkind_np(&attr, PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP)`, and `#define _GNU_SOURCE` at the top of `db.c`.
1. **`COMMIT` under the read lock**: take a second lock, a mutex for `COMMIT` only, then the read lock.
1. **The `commit` mode of `db_bench`**: `./db_bench run 5000 8 2 50000 commit` sends a `COMMIT` every 500 ms, and prints how long each took.
   Compare it with the wait of a `PUT`, with each lock.
1. **A short `GET`**: fill the database with 100 records instead of 50,000, and compare the two locks again.

## Questions to answer

* Why does `GET` take a lock at all?
* With the default lock and 8 readers, why does a `PUT` wait so long?
* Why does the server with the mutex not get faster with more readers?
* Can a thread that holds the read lock take the write lock, to change what it has read?

## Discussion points

* **A read-write lock trades the writers' wait for the readers' throughput.**
  Which one matters depends on the program.
* **Two locks are always taken in the same order.**

## References

* `man 3 pthread_rwlock_rdlock`, `man 3 pthread_rwlock_wrlock`
* `man 3 pthread_rwlockattr_setkind_np`
* Session 08, [`bonus-03-synchronized-db`](../../08-concurrency-live/bonus-03-synchronized-db)
