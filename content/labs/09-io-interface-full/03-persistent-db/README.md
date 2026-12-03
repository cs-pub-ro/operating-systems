# Exercise 03: A Database That Survives the Program

**Tools:** GCC, Make, xxd, strace

**Directory**: `03-persistent-db/`

## Goal

Add a `commit` command to the in-memory database of session 03.
The command writes the whole database to a file in a binary format, and the file must never be left partly written.
You will learn to convert a structure in memory into bytes in a file and back, and what `write()` has and has not done when it returns.

## Background

`db.c` contains the database of session 03, `bonus-in-mem-database`, with its functions unchanged: a growable array of records, each with an `id` and a `name` of up to 31 characters.
The program reads commands from standard input: `add <id> <name>`, `del <id>`, `print`, and the new command, `commit`.
At start, it loads the file written by the last commit, `db.bin` unless another file is named.
Changes that are not committed when the input ends are lost.

### The format

```text
"SODB"          4 bytes   what kind of file this is
version         uint32_t  1
count           uint32_t  the number of records
count records, each:
    id          int32_t
    length      uint32_t  the length of the name, less than 32
    name        length bytes, no '\0'
```

Every integer is written as exactly 4 bytes, through a variable of a fixed-width type (`int32_t`, `uint32_t`), whatever the sizes of `int` and `size_t` are on the machine.
The byte order is that of the machine, little-endian on x86-64.
The magic and the version let `db_load()` refuse a file that is not a database file, or one written by a later version of the program.
The length before each name tells the reader how many bytes to read, so the reader knows where the name ends, whatever bytes it contains.

### A commit that is never partly done

A simple commit opens `db.bin` with `O_TRUNC` and writes the records.
From the `open()` to the last `write()`, the file contains neither the old database nor the new one, and if the program or the machine stops during that time, the disk keeps the incomplete file.

The commit in this exercise does not change `db.bin` until the new database is complete:

1. Write the database to a new file next to the old one, `db.bin.tmp`.
1. Call `fsync()` on it.
   `write()` returns when the bytes are in the kernel's page cache, in memory, and the kernel writes them to the disk later, usually within about 30 seconds.
   `fsync()` returns when they are on the disk.
1. Call `close()` on it, and check the result: an error that the kernel could not report earlier can be reported there.
1. Call `rename("db.bin.tmp", "db.bin")`, which replaces `db.bin` with the new file in one step: a program that opens `db.bin` gets either the old file or the new one, never a mix of the two.

If any step fails, the program removes the temporary file and leaves `db.bin` unchanged.

Files:

* `db.c` — the database, `db_load()`, and the two functions of the exercise.
* `input.txt` — four additions, a deletion, a `print` and a `commit`.
* `test.sh` — checks the bytes of the file against the expected bytes of the format, the reload, which changes are lost and which are kept, damaged files, the order of the system calls, and a commit that cannot be written.

## Build & Run

```console
make
./db < input.txt
```

```text
db.bin: 0 record(s) loaded
db.bin: 3 record(s) committed
Database holds 3 record(s) (capacity 4):
  [1] alice
  [3] carol
  [4] dave
```

The `print` command comes before `commit` in `input.txt`, but its output appears after the commit message.
When standard output is a pipe or a file, the C library buffers it and writes it at the end, while the messages go to standard error, which is not buffered.
On a terminal, the output appears in the order of the input.

```console
echo print | ./db
```

```text
db.bin: 3 record(s) loaded
Database holds 3 record(s) (capacity 4):
  [1] alice
  [3] carol
  [4] dave
```

## Results and Explanations

### TODO 1 — `db_write()`

```C
static int db_write(const struct database *db, int fd)
{
	uint32_t version = DB_VERSION, count = db->count, len;
	int32_t id;
	size_t i;

	if (write_all(fd, DB_MAGIC, DB_MAGIC_LEN) < 0 ||
	    write_all(fd, &version, sizeof(version)) < 0 ||
	    write_all(fd, &count, sizeof(count)) < 0)
		return -1;

	for (i = 0; i < db->count; i++) {
		id = db->records[i].id;
		len = strlen(db->records[i].name);
		if (write_all(fd, &id, sizeof(id)) < 0 ||
		    write_all(fd, &len, sizeof(len)) < 0 ||
		    write_all(fd, db->records[i].name, len) < 0)
			return -1;
	}

	return 0;
}
```

Every field is copied into a variable of the type the format specifies, and written with the `sizeof` of that variable.
`db->count` is a `size_t`, 8 bytes on x86-64; written directly, it would make the header 4 bytes longer than the format and than `db_load()` expects.
`DB_MAGIC_LEN` is 4: the magic is written without the `'\0'` of the string literal.

### The bytes of the file

```console
xxd db.bin
```

```text
00000000: 534f 4442 0100 0000 0300 0000 0100 0000  SODB............
00000010: 0500 0000 616c 6963 6503 0000 0005 0000  ....alice.......
00000020: 0063 6172 6f6c 0400 0000 0400 0000 6461  .carol........da
00000030: 7665                                     ve
```

| Offset | Bytes | Field | Value |
| --- | --- | --- | --- |
| 0 | `534f4442` | magic | `SODB` |
| 4 | `01000000` | version | 1, little-endian: the low byte first |
| 8 | `03000000` | count | 3 |
| 12 | `01000000` `05000000` `616c696365` | record | id 1, 5 bytes, `alice` |
| 25 | `03000000` `05000000` `6361726f6c` | record | id 3, 5 bytes, `carol` |
| 38 | `04000000` `04000000` `64617665` | record | id 4, 4 bytes, `dave` |

The header has 12 bytes, and each record has 8 bytes plus its name: 12 + 13 + 13 + 12 = 50 bytes, the size of the file.
The records do not line up with the 16-byte lines of the dump: unlike the same records in memory, nothing in the file is padded or aligned.
An empty database is the header alone, 12 bytes, with a count of 0: `534f 4442 0100 0000 0000 0000`.

### TODO 2 — `db_commit()`

```C
fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
if (fd < 0) {
	perror(tmp_path);
	return -1;
}

if (db_write(db, fd) < 0)
	goto fail;
if (fsync(fd) < 0)
	goto fail;
if (close(fd) < 0) {
	fd = -1;
	goto fail;
}
fd = -1;

if (rename(tmp_path, path) < 0)
	goto fail;

return 0;

fail:
saved_errno = errno;
if (fd >= 0)
	close(fd);
unlink(tmp_path);
errno = saved_errno;
perror(tmp_path);
return -1;
```

`O_TRUNC` empties a `db.bin.tmp` left by a commit that was killed.
`0644` is the permission of the new file, read and write for its owner and read for everyone else, before the `umask` removes bits from it.
On a failure, the program saves `errno` before calling `close()` and `unlink()`, which can change it, so that `perror()` reports the step that failed and not the cleanup.
After a failed `close()`, the descriptor is released anyway, and must not be closed again.

```console
strace -e trace=openat,write,fsync,close,rename ./db < input.txt
```

```text
openat(AT_FDCWD, "db.bin.tmp", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 3
write(3, "SODB", 4)                     = 4
write(3, "\1\0\0\0", 4)                 = 4
write(3, "\3\0\0\0", 4)                 = 4
write(3, "\1\0\0\0", 4)                 = 4
write(3, "\5\0\0\0", 4)                 = 4
write(3, "alice", 5)                    = 5
...
write(3, "dave", 4)                     = 4
fsync(3)                                = 0
close(3)                                = 0
rename("db.bin.tmp", "db.bin")          = 0
```

What is on the disk if the machine stops after a given call:

| Stopped after | `db.bin` | `db.bin.tmp` | The next start loads |
| --- | --- | --- | --- |
| `openat()` or any `write()` | the previous commit | partly written, or empty | the previous commit |
| `fsync()`, `close()` | the previous commit | the new commit, complete | the previous commit |
| `rename()` | the new commit | removed | the new commit |

In no case is `db.bin` damaged.
An interrupted commit loses only that commit, never the previous one, and the next commit empties the `db.bin.tmp` that is left.
Without the `fsync()`, the rename could reach the disk before the bytes of the file, and a crash right after it would leave an empty `db.bin`.
ext4 handles this one case itself, by flushing a file that is renamed over another one; most file systems do not, and a program should not rely on it.

`fsync()` is the only slow call of the commit: 0.7 to 1.1 ms here, on ext4 on an NVMe disk, and up to 8 ms for a 159 KB file of 10,000 records.
On `/tmp`, which is a `tmpfs` in memory, it returns immediately, because there is no disk to wait for.

### Files that `db_load()` refuses

```console
cp db.bin bad.bin
truncate -s -1 bad.bin
./db bad.bin
```

```text
bad.bin: not a database file, or a damaged one
```

The exit status is 1, and `bad.bin` is not changed.
The program gives the same answer for a file with an extra byte at the end, for a file with another version number, and for a text file, as in `./db input.txt`.
A file that does not exist is not an error: it is an empty database, the state before the first commit.

### A commit that cannot be written

```console
chmod a-w .
printf 'add 9 zed\ncommit\n' | ./db
chmod u+w .
```

```text
db.bin: 3 record(s) loaded
db.bin.tmp: Permission denied
db.bin: commit failed, the file holds the previous commit
```

Creating `db.bin.tmp` needs write permission on the directory, so the commit fails at its first step; `db.bin` still has the three records, and no temporary file is left.
The program continues after a failed commit, so that the commit can be retried, and ends with status 0.

## References

* `man 2 open`, `man 2 write`, `man 2 fsync`, `man 2 close`, the notes on errors
* `man 2 rename`, the paragraph on atomic replacement
* `man 3type intN_t`, the fixed-width integer types
* `man 1 xxd`, `man 1 truncate`
