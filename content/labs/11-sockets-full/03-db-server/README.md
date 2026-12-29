# Exercise 03: The Database over TCP

**Tools:** GCC, Make, nc, od

**Directory**: `03-db-server/`

## Goal

Reference implementation of the in-memory database of [session 07](../../07-parallel-full/bonus-synchronized-db) and [session 09](../../09-io-interface-full/04-persistent-db), served over TCP to several clients at once.
It puts together the threads of exercise 02, a lock shared by them, a protocol of text lines over a stream, and a file that is replaced in one step.

## Background

| Command | Reply |
| --- | --- |
| `PUT <id> <name>` | `OK`, or `ERROR out of memory` |
| `GET <id>` | `OK <name>`, or `NOT_FOUND` |
| `DELETE <id>` | `OK`, or `NOT_FOUND` |
| `COMMIT` | `OK <count> records`, or `ERROR <reason>` |
| `QUIT` | `OK bye`, then the server closes the connection |
| anything else | `ERROR bad command` |

The file is the one of session 09: the records one after another, 36 bytes each, an `int` and 32 characters for the name, with no header.
The server loads it at startup, if it exists.

The server listens on `127.0.0.1` only: anyone who can connect can change the database.

Files:

* `db.h`, `db.c` - the database: the array of records, its mutex, `db_commit()` and `db_load()`.
* `db_server.c` - the server: the threads, the reading of lines, the commands.
* `test.sh` - the replies to every command and to malformed ones, a line too long, commands in pieces and together, `QUIT`, the file after `COMMIT`, a restart, eight clients changing the database at once, a `COMMIT` that cannot write, and a file that is not a whole number of records.

## Build & Run

```console
make
./db_server 5000 data.db
```

```console
printf 'PUT 1 alice\nPUT 2 bob\nGET 1\nGET 7\nDELETE 2\nGET 2\nput 3 carol\nPUT 3 carol and more\nCOMMIT\nQUIT\n' | nc localhost 5000
```

```text
OK
OK
OK alice
NOT_FOUND
OK
NOT_FOUND
ERROR bad command
ERROR bad command
OK 1 records
OK bye
```

```console
od -A d -t d4 -N 4 data.db
od -A d -c -j 4 -N 16 data.db
```

```text
0000000           1
0000004
0000004   a   l   i   c   e  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
0000020
```

The file is 36 bytes long.
After a restart, the server prints `[server] 1 records loaded from data.db`, and `GET 1` answers `OK alice`.

## Results and Explanations

### Reading a stream as lines

`connection()` is given, and it is where the protocol meets TCP.
The client's `send()` calls do not arrive as separate pieces: `"PU"` then `"T 5 x\nGET 5\n"` can be received as one block, or as five.
`fdopen()` makes a `FILE *` of the socket, and `fgets()` collects bytes until a newline, with as many `recv()` calls as it takes, and keeps whatever came after the newline for the next call.
A line longer than the buffer is skipped up to its newline and gets `ERROR line too long`; the connection goes on.

The replies are not written through the `FILE *`: `reply()` sends them with `send_all()`, at once, so that a reply never waits in a buffer of the C library.
`fclose()` at the end closes the socket.

### TODO 1: the lock

```C
pthread_mutex_lock(&db->lock);

i = find(db, id);
if (i >= 0) {
	memcpy(name, db->records[i].name, NAME_LEN);
	rc = 0;
}

pthread_mutex_unlock(&db->lock);
```

All the threads use one array, and `db_put()` can move it with `realloc()` when it grows.
Without the lock, four clients that each send 1,000 `PUT` commands at once stopped the server every time, in five runs:

```text
realloc(): invalid next size
```

The allocator found its own data overwritten, and aborted.
`db_get()` copies the name while it holds the lock, because once the lock is released the record can move.

### TODO 2: `COMMIT`

```C
pthread_mutex_lock(&db->lock);

fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
if (fd < 0)
	goto out;
if (write_all(fd, db->records, db->count * sizeof(struct record)) < 0)
	goto fail;
if (fsync(fd) < 0)
	goto fail;
if (close(fd) < 0) {
	fd = -1;
	goto fail;
}
fd = -1;
if (rename(tmp, path) < 0)
	goto fail;
```

The skeleton opens `data.db` with `O_TRUNC` and writes into it.
Between the two, the file is empty, and an error or a crash in the middle leaves it short.

The new records go to `data.db.tmp`, next to the old file.
`fsync()` waits until they are on the disk, and `rename()` replaces `data.db` with the new file in one step.
Until `rename()`, `data.db` is the old file, complete; after it, the new one, complete.
On an error, the temporary file is removed and `errno` is kept for the reply:

```text
ERROR Permission denied
```

in a directory without write permission, with `data.db` unchanged.

The lock is held for the whole commit, so the file has the records as they were at one moment, and two commits do not write the same temporary file at once.

### TODO 3: `PUT` and `DELETE`

```C
if (sscanf(line, "PUT %d %31s %c", &id, name, &extra) == 2) {
```

`%31s` stops at 31 characters, the size of `name` without its terminator.
The `%c` after the arguments matches anything left on the line, so `sscanf()` returns 3 for `PUT 3 carol and more`, or for a name of more than 31 characters, and the command is refused instead of cut short.

### TODO 4: the threads

As in exercise 02.
The test runs eight clients at once, each sending 2,000 `PUT` and 2,000 `GET` commands; every reply was right, and `COMMIT` wrote 16,002 records.

## References

* `man 3 fdopen`, `man 3 fgets`, `man 3 sscanf`
* `man 2 rename`, `man 2 fsync`
* `man 3 pthread_mutex_lock`
* Session 07, [`bonus-synchronized-db`](../../07-parallel-full/bonus-synchronized-db), and session 09, [`04-persistent-db`](../../09-io-interface-full/04-persistent-db)
