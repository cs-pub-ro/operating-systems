# Instructor Notes: A Database That Is Still There Tomorrow

## Purpose

The exercise that joins this session to the two before it: a file of records, used by several threads.
The I/O is four small pieces, each of one or two calls.
What students should take away is larger than the code: a file as an array on disk, and the file pointer as shared state that a "read-only" function writes.

The skeleton is the reference solution of session 07's `bonus-synchronized-db`, working, with the database file name accepted and ignored.
Students who did not do that bonus are not at a disadvantage: nothing of the locking has to be invented, only kept.

## Expected answers

* **TODO 1**: `int fd` in the place of `records` and `capacity`.
* **TODO 2**: `open(path, O_RDWR | O_CREAT, 0644)`; the size by `lseek(fd, 0, SEEK_END)` or `fstat()`; `count = size / sizeof(struct record)`; a size that is not a multiple refused.
* **TODO 3**: under the lock, `lseek()` to `count * sizeof(record)` and `write()`; or `pwrite()` at that offset.
  The record zeroed before it is filled.
* **TODO 4**: under the lock, `lseek()` to 0 and `read()` in a loop; or `pread()` at `i * sizeof(record)`.
* **TODO 5**: `fsync()` and `close()`, both checked.

A solution with `pread()` and `pwrite()` is right, and its author should be asked whether `db_find()` still needs the lock: for the pointer no, for `count` yes, and `FURTHER.md` has the version that takes it only to copy `count`.

## Things students get wrong

* **`O_TRUNC` in `db_open()`**: every run starts from an empty database, which is what the skeleton did, so it can go unnoticed for a while.
  "Run it twice" is the first check for this reason.
* **`O_CREAT` with no mode**: the file is created with whatever permissions were on the stack, and the second run fails with *Permission denied*.
* **`O_WRONLY`**: adds work, every find fails, with `read()` returning -1 and *Bad file descriptor*.
* **`O_APPEND` to avoid the `lseek()`**: works, and is a good idea; see `FURTHER.md`.
* **The record not zeroed**: the program works.
  `xxd` shows bytes after the name that nobody put there, and Valgrind says *Syscall param write(buf) points to uninitialised byte(s)*.
  It is the one place in these sessions where uninitialized memory leaves the process, and worth the minute.
* **The lock dropped between `lseek()` and `write()`**, or taken inside the loop of `db_find()` once per record: the same failures as no lock, less often.
* **`db_find()` without the lock**, on the argument that it only reads: the README makes them try it.
  A student who used `pread()` sees no failure here, and should be told why.
* **`fopen()` and `fwrite()`**: can be made to work, and then every thread shares one buffer as well as one pointer, and a find does not see an add that is still in the buffer.
  Steer back to system calls.
* **Writing the record as text with `dprintf()`**: the records are then of different lengths and record *i* cannot be found without reading the ones before it.
  That is the argument for fixed-size records; let them say it.

## Verified reference values

AMD Ryzen 9 9900X, Linux 6.14; four command files of 500 adds and 500 finds, unless said otherwise.

| Fact | Value |
| --- | --- |
| The skeleton, in memory | 0.002 s |
| The solution, file in `/tmp` (tmpfs) or on ext4 | 0.17 s |
| System calls of one run | 1,199,568 `read`, 4,001 `lseek`, 2,001 `write`, 1 `fsync` |
| No lock in `db_find()` | 46, 62, 96 of 2,000 finds successful in three runs; id sum 4,865,486,665 against 5,000,499,000 |
| `pread()`/`pwrite()`, lock held only to copy `count` in `db_find()` | 0.07 s, all finds successful |
| 128 records per `read()` | 0.005 s |
| 5,000 adds and finds per file: one record per `read()`, 128 per `read()` | 12 to 16 s, 0.19 s |
| `fsync()` after every add, ext4 on NVMe | 10.3 s |
| Two processes on one file at the same time, two command files each | 1,000 records in the file |
| The same with `O_APPEND` and no `lseek()` in `db_add()` | 2,000 records, the right sum; 413 and 541 of 1,000 finds successful |
| `make test` | five runs of two passes with eight threads, `PASSED`, about 8 s |

## Practical notes

* `gen_commands.sh` makes files a tenth of the size of session 07's, 500 adds each, because a find is now a loop of system calls; with session 07's 5,000 the reference solution takes a quarter of a minute.
* Running the same command files twice adds every id a second time.
  Finds return the first match, so they still succeed; duplicates are not checked, as they were not in session 07.
* `check_db.sh` reads the file with `od -t d4 -w36`: one record per line as nine integers, of which the first is the id.
  It depends on the layout of `struct record`, 36 bytes with no padding, and on nothing in `db.c`.
* `*.db` and `commands-*.txt` are in `.gitignore`.
* The file is not portable: the id is in the byte order of the machine that wrote it.
  A question for a fast student, not for the room.
