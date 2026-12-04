# Exercise 04: A Database That Is Still There Tomorrow

**Tools:** GCC, Make, xxd, strace

**Directory**: `04-persistent-db/`

## Goal

Store the records of the session 07 database in a file instead of an array, so that each run finds the records added by the previous runs.
After this exercise you will be able to store fixed-size records in a file, read record *i* back, and explain why threads that share an open file have to take turns.

## Background

`db.c` is the complete synchronized database from session 07: a growing array on the heap, a mutex, and one thread per command file.
It now takes the name of a database file as its first argument, but does not use it yet.
If you run it twice, the second run starts empty, because the process's memory is released when the process ends.

A file keeps its contents after the process ends.
Every record is exactly 36 bytes, so the file can serve as the array: record *i* is the 36 bytes at offset `i * sizeof(struct record)`, and the number of records is the file size divided by 36.

```c
write(fd, &record, sizeof(record));	/* the bytes of the struct, as they are in memory */
```

The file contains no text and no separators.
The bytes of each record are written exactly as they are in memory, and a `read()` of the same size brings them back.

The file is opened **once**, and all threads use the same descriptor.
The file pointer belongs to the open file, not to a thread, so when one thread moves it, it moves for all of them.

## Your Task

First run the program twice and note what it prints.
Then open `db.c` and complete the five TODOs.

1. **`struct database`**: decide what it should hold now.
1. **`db_open()`**: open the file, create it if it does not exist, and keep its existing contents; compute the record count from the file size.
1. **`db_add()`**: write the new record after the last one.
1. **`db_find()`**: read the records, starting from the first one.
1. **`db_close()`**: close the file, and make sure the records are on the disk before the program reports that it is done.

## Build & Run

```console
make
./gen_commands.sh
./db data.db commands-*.txt
./db data.db
```

`gen_commands.sh` writes four files, each with 500 `add` and 500 `find` commands.
`./check_db.sh data.db commands-*.txt` reads the database file without using your program, and prints the number of records and the sum of their ids.
Run `rm data.db` to start again with an empty database.

## Check Your Work

* Run the program with the command files twice, then with no command files.
  The count at the start of each run equals the count at the end of the previous run, and every `find` succeeds.
* `check_db.sh` agrees with the command files: after one run, the number of records and the sum match; after two runs, both are doubled.
  Repeat the test ten times, starting from an empty file each time; one correct run proves nothing.
* Look at the file with `xxd data.db | head`, and find the id and the name of the first record.
  You should be able to explain every byte of it.
* Remove the lock from `db_find()` and run the program.
  `db_find()` only reads, but some finds fail and `check_db.sh` reports a damaged file.
  Explain both problems in terms of the file pointer.
* Compare the running time with the time the in-memory version printed, and count the system calls with `strace -c -f`.
  Explain where the time is spent.
* Add a byte to the file (`printf x >> data.db`) and run the program again.
  Decide what `db_open()` should report for that file, and implement it.
