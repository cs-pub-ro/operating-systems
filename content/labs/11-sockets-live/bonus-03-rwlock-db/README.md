# Bonus 03: The Database with a Read-Write Lock

**Tools:** GCC, Make, nc

**Directory**: `bonus-03-rwlock-db/`

## Goal

Replace the mutex of the database server of exercise 03 with a read-write lock, and measure what changes.
After this exercise you will be able to say when a read-write lock helps, and what it costs the threads that write.

## Background

A mutex lets one thread in at a time.
A `GET` changes nothing, and several of them could read the array at the same time.
A read-write lock, `pthread_rwlock_t`, has two ways in:

* `pthread_rwlock_rdlock()`, for a thread that only reads: any number of them can hold it at once;
* `pthread_rwlock_wrlock()`, for a thread that changes the data: it waits until nobody holds the lock, and then holds it alone.

Both are released with `pthread_rwlock_unlock()`.

`db_bench` loads the server.
`./db_bench fill <file> <count>` writes a database file of `count` records, for the server to load.
`./db_bench run <port> <readers> <seconds> <count>` connects `readers` clients that send `GET` commands, one after another, and prints how many were answered.
With `put` at the end, one more client sends a `PUT` every 10 ms, and `db_bench` also prints the average and the longest wait of a `PUT`.

## Your Task

1. **Copy** `db.h`, `db.c` and `db_server.c` from your `03-db-server/`.
1. **Measure** the server as it is, with the mutex (see below), for 1, 4 and 8 readers, then for 8 readers with `put`.
1. **Change the lock**: the type in `db.h`, and its creation and destruction.
1. **Lock for reading** in `db_get()`, and for writing in `db_put()`, `db_delete()` and `db_commit()`.
1. **Measure** again.

## Build & Run

```console
make
./db_bench fill bench.db 50000
./db_server 5000 bench.db
```

and, in a second terminal:

```console
./db_bench run 5000 8 2 50000
./db_bench run 5000 8 2 50000 put
```

## Check Your Work

* The checks of exercise 03 still work.
* Compare the number of `GET` answered each second, with the mutex and with the read-write lock, for 1, 4 and 8 readers.
  `nproc` gives the number of processors, which limits how many readers run at once.
* Compare how long a `PUT` waits, with each lock, while 8 readers are busy.
  Run it a few times.
* `db_commit()` only reads the records.
  Explain why it takes the lock for writing.
