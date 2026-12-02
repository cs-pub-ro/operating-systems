# Exercise 04: A Database That Is Still There Tomorrow

**Tools:** GCC, Make, xxd, strace

**Directory**: `04-persistent-db/`

## Goal

Keep the records of the session 07 database in a file instead of in an array, so that what one run adds, the next run finds.
Afterwards you will be able to store fixed-size records in a file, read record *i* back, and say why threads that share an open file have to take turns.

## Background

`db.c` is the synchronized database of session 07, complete: a heap array that grows, a mutex, one thread per file of commands.
It now takes the name of a database file as its first argument, and does nothing with it.
Run it twice: the second run starts from nothing, because memory ends with the process.

A file does not.
Every record is the same 36 bytes, so the file can be the array: record *i* is the 36 bytes at offset `i * sizeof(struct record)`, and the number of records is the size of the file divided by 36.

```c
write(fd, &record, sizeof(record));	/* the bytes of the struct, as they are in memory */
```

No text, no separators: what is in memory goes to the file, and comes back with a `read()` of the same size.

The file is opened **once**, and all the threads use that one descriptor.
The file pointer belongs to the open file, not to a thread: when one thread moves it, it has moved for all of them.

## Your Task

Run the program first, twice, and note what it prints.
Then open `db.c` and complete the five TODOs.

1. **`struct database`** — decide what it holds now.
1. **`db_open()`** — open the file, creating it if needed, keeping what is in it; work out the count from its size.
1. **`db_add()`** — write the record after the last one.
1. **`db_find()`** — read the records from the first one on.
1. **`db_close()`** — close the file, and make sure the records are on the disk before the program says it is done.

## Build & Run

```console
make
./gen_commands.sh
./db data.db commands-*.txt
./db data.db
```

`gen_commands.sh` writes four files of 500 `add` and 500 `find` commands each.
`./check_db.sh data.db commands-*.txt` reads the database file without your program, and says how many records it holds and what their ids add up to.
`rm data.db` starts again from nothing.

## Check Your Work

* Run with the command files twice, then with none.
  The count at the start of a run is the count at the end of the one before, and every `find` is successful.
* `check_db.sh` agrees with the command files: after one run the same number of records and the same sum, after two runs twice each.
  Run it ten times over, from an empty file each time; one good run proves nothing.
* Look at the file with `xxd data.db | head`, and find the id and the name of the first record.
  Every byte of it should be one you can account for.
* Take the lock out of `db_find()` and run.
  It only reads, and yet finds fail and `check_db.sh` shows a damaged file.
  Explain both in terms of the file pointer.
* Compare the time with the one the in-memory version printed, and count the system calls with `strace -c -f`.
  Say where the time goes.
* Add a byte to the file (`printf x >> data.db`) and run again.
  Decide what your `db_open()` should say about that file, and make it say so.
