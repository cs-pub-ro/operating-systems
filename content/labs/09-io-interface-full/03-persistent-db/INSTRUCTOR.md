# Instructor Notes: A Database That Survives the Program

## Purpose

The exercise converts data in memory into a file and back, with a format designed for it.
It also shows three things that a successful `write()` does not guarantee: that every byte was written, that the bytes are on the disk, and that the file on disk is complete.
Students should leave knowing why every field of a binary format has a fixed size, why the names are stored with their length, and the sequence of temporary file, `fsync()`, `close()` and `rename()` that programs use to save a file safely.

## How the task usually goes

1. Students recognise the database from session 03 and start with `db_write()`.
   The function is short; the common mistakes are in the sizes of the fields (below).
1. The check is `./db < input.txt`, then `echo print | ./db`: if the second run prints the three records, the two functions match `db_load()`.
   If it prints `not a database file`, ask them to dump `db.bin` and compare the bytes of the header with the format.
1. `db_commit()` is the part to discuss.
   Before students write it, ask what is on the disk if the machine stops after the third `write()` of a commit that overwrites `db.bin` in place.
1. Run the `strace` item of `Check Your Work` on the projector, with the table of the full README that lists what is on the disk after each call.

## Points to stress

* **The layout of data in memory is not a file format.**
  Sizes, padding, byte order and the bytes after a `'\0'` depend on the machine and the compiler; a format specifies all of them.
* **Fields stored with their length**: the reader never has to guess where a field ends.
* **When `write()` returns, the bytes are in the kernel**; when `fsync()` returns, they are on the disk.
* **Never overwrite the only good copy**: write the new copy next to it, write it to the disk, and `rename()` it over the old one.

## Things students get wrong

* **`db->count` written directly**: it is a `size_t`, 8 bytes, so the header is 16 bytes and `db_load()` refuses the file or reads a wrong count.
* **`sizeof(DB_MAGIC)`**: 5, including the `'\0'`, so every byte after it is shifted by one.
* **The name written with `sizeof(name)`, 32 bytes, or with `strlen() + 1`**: the length field and the bytes do not match, and the load fails on the next field.
* **`rename()` before `fsync()` and `close()`**: passes every test except the one on the order of the calls; ask what a crash right after the rename leaves on the disk.
* **Writing directly into `db.bin` with `O_TRUNC`**: passes every test except the one on the order of the calls; the kill item of `FURTHER.md` shows the consequence.
* **`O_CREAT` without `O_TRUNC`**: works until a killed commit leaves a longer `db.bin.tmp`.
  The next, shorter commit then keeps the end of the old temporary file, and the following start refuses the file because of the bytes after the last record.
* **No `unlink()` on failure**: a failed commit leaves `db.bin.tmp` behind.
* **`perror()` after the cleanup**: `close()` or `unlink()` can change `errno`, and the message then reports the wrong error.
* **Testing in `/tmp`**: everything works and `fsync()` takes no time, because `/tmp` is in memory.
  Mention this when a student times the commit.

## Verified reference values

Measured on Ubuntu 24.04, gcc 13.3, glibc 2.39, x86-64; the directory on ext4 on NVMe.

| Fact | Value |
| --- | --- |
| `./db < input.txt` | `0 record(s) loaded`, `3 record(s) committed`, records 1, 3 and 4 |
| `db.bin` for `input.txt` | 50 bytes: `534f4442 01000000 03000000`, then `01000000 05000000 alice`, `03000000 05000000 carol`, `04000000 04000000 dave` |
| An empty database | 12 bytes: `534f4442 01000000 00000000` |
| A commit under `strace` | `openat` of `db.bin.tmp`, 12 writes, `fsync`, `close`, `rename` |
| `fsync()` of a 50-byte file | 0.7 to 1.1 ms; 8 ms for 158,906 bytes |
| 10,000 records committed | 30,005 writes, 158,906 bytes |
| The array written as it is | 108 bytes, 36 per record, zeros after each name |
| Killed with `kill -9` before the `fsync()` | `db.bin` is the previous commit, 50 bytes; `db.bin.tmp` 61 bytes; the next start loads 3 records |
| `truncate -s -1`, an extra byte, another version, `input.txt` | `not a database file, or a damaged one`, exit status 1, the file unchanged |
| A read-only directory | `db.bin.tmp: Permission denied`, `commit failed, the file holds the previous commit`, exit status 0 |
| `make test` | the bytes against the format, reload, lost changes, a second commit, the empty database, a negative id and a 31-character name, no temporary file left, 6 damaged or unrelated files, the order of the calls, a read-only directory |

## Practical notes

* The skeleton builds, with warnings that `write_all()` and `db_write()` are unused, and runs: every `commit` reports `commit failed`, no file is created, and `print` prints the records.
* `chmod a-w .` makes the exercise directory read-only, and `make` fails in it until `chmod u+w .`; tell the students before they try it.
* The program continues after a failed commit and ends with status 0, by design, so that the commit can be retried, as in a database that reads commands.
* When standard output is not a terminal, the output of `print` appears after the messages of `commit`, because standard output is buffered; the README explains it, and it is the stream buffering of demo 01.
* `db.bin` and `db.bin.tmp` are git-ignored and removed by `make clean`.
