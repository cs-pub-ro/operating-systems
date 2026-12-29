# Instructor Notes: The Database with a Read-Write Lock

## Purpose

A lock that lets readers in together, measured against the mutex, with its cost: writers that wait.
The change is a few lines; the exercise is the measurement and its explanation.

## Expected answers

* The type in `db.h`, `pthread_rwlock_init()` and `pthread_rwlock_destroy()` in `db.c`.
* `pthread_rwlock_rdlock()` in `db_get()`; `pthread_rwlock_wrlock()` in `db_put()`, `db_delete()`, `db_commit()` and `db_load()`.
* The explanation of the write lock in `db_commit()`: two commits would write the same temporary file.

## Things students get wrong

* **`rdlock` in `db_put()`** because "it only adds a record": two `PUT` commands then `realloc()` the array together.
* **`rdlock` in `db_commit()`**: correct for the data, wrong for the temporary file.
* **Measuring with a small database**: with 100 records the locks are equal, and students conclude that the read-write lock is useless.
* **Measuring on a VM with 1 or 2 processors**, and expecting the eightfold gain of the full README.

## Verified reference values

Measured on 22 processors, 50,000 records, 2 seconds a run:

| Fact | Value |
| --- | --- |
| `GET` a second, mutex, 1 / 4 / 8 readers | 11,112 / 15,808 / 13,532 |
| `GET` a second, read-write lock, 1 / 4 / 8 readers | 10,948 / 53,934 / 98,842 |
| Server held to 2 processors, 4 or 8 readers | mutex about 22,000, read-write lock about 42,000 |
| 100 records, 8 readers | about 329,000 with either lock |
| `PUT` every 10 ms with 8 readers, mutex | 200 of 200, 0.9 ms on average, 5.5 ms at most |
| The same, read-write lock | 116 of 200, 17.2 ms on average, 90.5 ms at most |
| The same, writers preferred | 200 of 200, 0.2 ms on average, 0.6 ms at most |
| `make test` | thirteen checks, `PASSED`; the speed check is skipped with fewer than 4 processors |

## Practical notes

* The live directory has only `db_bench.c` and a `Makefile`: `make` fails until the files of exercise 03 are copied in.
* `pthread_rwlockattr_setkind_np()` needs `#define _GNU_SOURCE` before the first `#include`, which overrides the `-D_POSIX_C_SOURCE` of the `Makefile`.
