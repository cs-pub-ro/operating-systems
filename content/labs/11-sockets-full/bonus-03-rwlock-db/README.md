# Bonus 03: The Database with a Read-Write Lock

**Tools:** GCC, Make, nc

**Directory**: `bonus-03-rwlock-db/`

## Goal

Reference implementation of the database server of exercise 03 with a read-write lock in place of the mutex, and `db_bench`, which measures it.
It shows when a read-write lock helps, by how much, and what it costs the threads that write.

## Background

```c
int pthread_rwlock_rdlock(pthread_rwlock_t *lock);
int pthread_rwlock_wrlock(pthread_rwlock_t *lock);
int pthread_rwlock_unlock(pthread_rwlock_t *lock);
```

Any number of threads can hold the lock for reading at the same time.
A thread that takes it for writing waits until nobody holds it, then holds it alone.
Session 08's [`bonus-03-synchronized-db`](../../08-concurrency-full/bonus-03-synchronized-db) used the same lock on the database in one process; here the readers are clients over TCP.

Files:

* `db.h`, `db.c` - the database of exercise 03, with `pthread_rwlock_t`.
* `db_server.c` - the server of exercise 03, unchanged.
* `db_bench.c` - `fill` writes a database file; `run` connects reader clients that send `GET` commands for random ids, and one more client that sends a `PUT` every 10 ms (`put`) or a `COMMIT` every 500 ms (`commit`), and prints how many requests were answered and how long they waited.
* `test.sh` - the checks of exercise 03, then 8 readers against 1, and `PUT` and `COMMIT` under load.

## Build & Run

```console
make
./db_bench fill bench.db 50000
./db_server 5000 bench.db
```

```console
./db_bench run 5000 8 2 50000
./db_bench run 5000 8 2 50000 put
```

```text
8 readers, 2.0 s: 197684 GET, 98842 per second, longest wait 3.6 ms
8 readers, 2.0 s: 188181 GET, 94090 per second, longest wait 3.2 ms
PUT: 116 answered, average wait 17.2 ms, longest 90.5 ms
```

## Results and Explanations

### The changes

In `db.h`, `pthread_mutex_t` becomes `pthread_rwlock_t`; in `db.c`, `pthread_rwlock_init()` and `pthread_rwlock_destroy()` replace the calls for the mutex.
`db_get()` takes the lock for reading.
`db_put()`, `db_delete()`, `db_commit()` and `db_load()` take it for writing.

`db_commit()` only reads the records, and still takes the lock for writing.
With the read lock, two `COMMIT` commands could run at the same time and write the same temporary file, and the file would hold a mix of the two.

### Readers

With 50,000 records, measured on a machine with 22 processors, 2 seconds for each run:

| Readers | Mutex: `GET` per second | Read-write lock: `GET` per second |
| --- | --- | --- |
| 1 | 11,112 | 10,948 |
| 4 | 15,808 | 53,934 |
| 8 | 13,532 | 98,842 |

`find()` goes through the array, up to 50,000 comparisons, and a `GET` holds the lock for most of the time of a request.
With the mutex, the requests are served one at a time, whatever the number of clients.
With the read-write lock, they run in parallel, up to the number of processors.
With the server held to 2 processors, `taskset -c 0,1 ./db_server 5000 bench.db`, the read-write lock reached about 42,000 `GET` a second from 4 readers on, and the mutex about 22,000.

With 100 records, the two locks gave the same, about 329,000 `GET` a second for 8 readers.
The lock is then held for a moment, and the time goes to the network: a read-write lock pays when the readers hold it long.

### Writers

With 8 readers and a `PUT` every 10 ms, on one run:

| Lock | `PUT` answered of 200 | Average wait | Longest wait |
| --- | --- | --- | --- |
| Mutex | 200 | 0.9 ms | 5.5 ms |
| Read-write lock | 116 | 17.2 ms | 90.5 ms |
| Read-write lock, writers preferred | 200 | 0.2 ms | 0.6 ms |

glibc's default read-write lock prefers readers.
A reader gets the lock as long as other readers hold it, even when a writer waits, and with 8 readers whose requests overlap, there is rarely a moment with no reader.
The writer waits for one: this is *starvation*.
`pthread_rwlockattr_setkind_np()` with `PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP`, a glibc extension, makes new readers wait behind a waiting writer, and the readers lost nothing measurable: about 96,000 `GET` a second.

### `COMMIT`

`COMMIT` writes 1.8 MB and calls `fsync()` while it holds the write lock.
On one run with 8 readers, a `COMMIT` waited 9.7 ms on average with the default lock, most of it for the readers to leave, and 2.9 ms with writers preferred.

## References

* `man 3 pthread_rwlock_rdlock`, `man 3 pthread_rwlock_wrlock`, `man 3 pthread_rwlock_unlock`
* `man 3 pthread_rwlockattr_setkind_np`
