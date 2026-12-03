# Exercise 03: A Database That Survives the Program

**Tools:** GCC, Make, xxd, strace

**Directory**: `03-persistent-db/`

## Goal

Add a `commit` command to the in-memory database of session 03.
The command writes the whole database to a file in a binary format, and the file must never be left partly written.
You will learn to convert a structure in memory into bytes in a file and back, and what `write()` has and has not done when it returns.

## Background

`db.c` contains the database you completed in session 03, `bonus-in-mem-database`: a growable array of records, each with an `id` and a `name` of up to 31 characters, and the `add` and `del` commands.
There are two new commands, `print` and `commit`; every command except `commit` works only in memory.
At start, `db_load()` reads the file written by the last commit, `db.bin` unless another file is named on the command line.
Changes that are not committed when the input ends are lost.

The format is described at the top of `db.c`: a header (`SODB`, a version, the number of records), then each record as its id, the length of its name, and the bytes of the name.
Every integer takes exactly 4 bytes, whatever its type is in memory.
The length before each name tells the reader where the name ends, whatever bytes it contains.
`db_load()` is already written; it reads exactly this format and refuses a file that does not follow it.

Writing the file is the easier part.
The harder part is a program or a machine that stops in the middle of a commit: a file that was being overwritten in place then contains neither the old database nor the new one.
To avoid this, write the new database to a new file next to the old one, and replace the old file with it once it is complete; `rename()` replaces a file in a single step.
Also, `write()` returns when the bytes are in the kernel's page cache, in memory; `fsync()` returns when they are on the disk.

## Your Task

Open `db.c` and complete the two TODOs.

1. **`db_write()`** — write the header and every record to a descriptor, in the format at the top of the file.
1. **`db_commit()`** — write the database into `db.bin.tmp`, flush it to the disk, and rename it over `db.bin`, cleaning up if any step fails.

## Build & Run

```console
make
./db < input.txt
echo print | ./db
```

The program reads commands until the end of its input; when you type them at the terminal, end the input with Ctrl-D.

## Check Your Work

* Commit, end the program, start it again and run `print`: the records must be the committed ones, without the changes made after the last commit.
* Dump `db.bin` with `xxd`, or with your `my_xxd`, and find every field of the format in it.
  Before looking at the size of the file, compute how many bytes it must have for the records of `input.txt`.
* Damage a copy of the file with `cp db.bin bad.bin; truncate -s -1 bad.bin`, and start the program on it with `./db bad.bin`; then try a copy with an extra byte at the end.
  The program must refuse both, and must not change the files.
* Run a commit under `strace -e trace=openat,write,fsync,close,rename` and read the calls in order.
  For each pair of consecutive calls, describe what would be on the disk if the machine stopped between them.
* Delete every record and commit, then describe the smallest file in this format.
* Make the commit fail, for instance by making the directory read-only (`chmod a-w .`, then `chmod u+w .` afterwards).
  The previous commit must still be there, and no `db.bin.tmp` may be left.
