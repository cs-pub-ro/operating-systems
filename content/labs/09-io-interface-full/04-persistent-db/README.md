# Exercise 04: A Database That Is Still There Tomorrow

**Tools:** GCC, Make, xxd, od, strace

**Directory**: `04-persistent-db/`

## Goal

Reference implementation of the persistent database: the records of the session 07 database are kept in a file, one after another, and a run of the program starts with whatever earlier runs left.
Two things are worked out in it: what a file of fixed-size records looks like, and why the mutex of session 07 is still needed, for a new reason.

## Background

The in-memory database was a heap array of `struct record`, a count and a capacity, behind a mutex.
The array is the part that dies with the process.

A file can be the array.
Every record is 36 bytes, a 4-byte `id` and 32 bytes of `name`, so:

* record *i* is at offset `i * 36` in the file;
* the number of records is the size of the file divided by 36;
* adding a record is writing 36 bytes at the end, and the file grows by itself: there is no capacity, and no `realloc()`.

The bytes written are the bytes of the struct as it is in memory, with no conversion to text.

The file is opened once, when the program starts, and its descriptor is shared by all the threads.
What they share with it is the **file pointer**.
It is kept in the kernel, with the open file, and there is one of it however many threads there are: an `lseek()` in one thread changes where the `read()` of another thread reads.

Files:

* `db.c` - the solution.
* `gen_commands.sh` - writes the command files.
* `check_db.sh` - counts the records in a database file and adds up their ids, with `od` and `awk`, without using `db`.
* `test.sh` - ten runs on eight command files, each checked with `check_db.sh`.

## Build & Run

```console
make
./gen_commands.sh
./db data.db commands-*.txt
./db data.db commands-*.txt
./db data.db
```

```text
records: 0 at the start, 2000 now
adds:    2000
finds:   2000, found 2000
errors:  0
4 thread(s), 0.166 s
records: 2000 at the start, 4000 now
adds:    2000
finds:   2000, found 2000
errors:  0
4 thread(s), 0.178 s
records: 4000 at the start, 4000 now
adds:    0
finds:   0, found 0
errors:  0
0 thread(s), 0.000 s
```

The second run starts with the 2,000 records of the first, and the third, given no commands, finds 4,000.

```console
./check_db.sh data.db commands-*.txt
```

```text
file:     144000 bytes, 4000 records of 36 bytes and 0 bytes over
in file:  4000 records, id sum 10000998000
commands: 2000 adds, id sum 5000499000
```

Two runs of the same commands: twice the records, twice the sum.

## Results and Explanations

### TODO 1 — the struct

```C
struct database {
	int fd;			/* the file the records are in             */
	size_t count;		/* how many records the file holds         */
	pthread_mutex_t lock;	/* protects the two above                  */
};
```

`records` and `capacity` are gone, with the `realloc()` that went with them.
`count` could be dropped too, and asked of the file every time with `lseek()`; it is kept because it is cheaper, and because it is the thing the lock protects that students already know.

### TODO 2 — `db_open()`

```C
db->fd = open(path, O_RDWR | O_CREAT, 0644);
if (db->fd < 0) {
	perror(path);
	return -1;
}

size = lseek(db->fd, 0, SEEK_END);
if (size < 0) {
	perror("lseek");
	close(db->fd);
	return -1;
}
if (size % sizeof(struct record) != 0) {
	fprintf(stderr, "%s: %lld bytes is not a whole number of records\n",
		path, (long long) size);
	close(db->fd);
	return -1;
}

db->count = size / sizeof(struct record);
```

The flags are the exercise.
`O_RDWR`, because the same descriptor adds and finds.
`O_CREAT`, so that the first run works, with permissions for the file it creates.
And **no `O_TRUNC`**: the habit from every program so far that wrote a file would empty the database at every start.

The size check is the only validation there is, and it catches the most likely damage: a program that died in the middle of writing a record.

### TODO 3 — `db_add()`

```C
memset(&record, 0, sizeof(record));
record.id = id;
strncpy(record.name, name, NAME_LEN - 1);

pthread_mutex_lock(&db->lock);

if (lseek(db->fd, db->count * sizeof(record), SEEK_SET) < 0)
	goto out;
if (write(db->fd, &record, sizeof(record)) != sizeof(record))
	goto out;

db->count++;
rc = 0;

out:
pthread_mutex_unlock(&db->lock);
```

Two calls: put the file pointer after the last record, and write.
Between them the pointer must not move, and it is shared, so the pair is a critical section, together with the `count` it is computed from.

The `memset()` is there for the file, not for the program.
All 36 bytes are written, and in memory only the id and the name up to its NUL would have a value; the rest of `name` would be whatever was on the stack, copied into a file that outlives the process.
With it, the file is exactly what it looks like:

```console
xxd data.db | head -n 5
```

```text
00000000: 4042 0f00 7573 6572 2d31 2d30 0000 0000  @B..user-1-0....
00000010: 0000 0000 0000 0000 0000 0000 0000 0000  ................
00000020: 0000 0000 4142 0f00 7573 6572 2d31 2d31  ....AB..user-1-1
00000030: 0000 0000 0000 0000 0000 0000 0000 0000  ................
00000040: 0000 0000 0000 0000 4242 0f00 7573 6572  ........BB..user
```

The first record is the first 36 bytes, up to offset 0x24.
Its id is `40 42 0f 00`: 1,000,000 is 0x000f4240, and the bytes are in the order the processor keeps them, least significant first.
Then come `user-1-0` and zeros to the end of the name.
The second record starts at 0x24 with `41 42 0f 00`, 1,000,001.

### TODO 4 — `db_find()`

```C
pthread_mutex_lock(&db->lock);

if (lseek(db->fd, 0, SEEK_SET) < 0)
	goto out;

for (i = 0; i < db->count; i++) {
	if (read(db->fd, &record, sizeof(record)) != sizeof(record))
		goto out;
	if (record.id == id) {
		*out = record;
		rc = 0;
		break;
	}
}

out:
pthread_mutex_unlock(&db->lock);
```

One `lseek()` to the first record, and then no more: each `read()` leaves the pointer at the next record.

In session 07 this function took the lock because `db_add()` could move the array while it was being read.
There is no array now, and the function writes nothing to the file.
It still changes something shared, on every line: the file pointer.

Without the lock in `db_find()`:

```text
records: 0 at the start, 2000 now
adds:    2000
finds:   2000, found 46
errors:  0
4 thread(s), 0.007 s
```

```text
file:     72000 bytes, 2000 records of 36 bytes and 0 bytes over
in file:  2000 records, id sum 4865486665
commands: 2000 adds, id sum 5000499000
```

Two failures, from one cause.

* **Finds fail.**
  Four threads are reading through one pointer.
  Each `read()` by any of them moves it on by a record, so a thread that is looking for its record sees every fourth one, and another thread's `lseek()` to 0 sends everybody back to the start.
* **The file is damaged**, although `db_add()` still takes the lock.
  A `read()` or an `lseek()` of an unlocked `db_find()` lands between the `lseek()` and the `write()` of an add, and the record is written wherever the pointer now is: over an older record.
  The count is right, because `count` is still protected, and the content is not.

A function that only reads data may still write state.
Here the state is in the kernel, which is why it is easy to miss.

### TODO 5 — `db_close()`

```C
if (fsync(db->fd) < 0) {
	perror("fsync");
	rc = -1;
}
if (close(db->fd) < 0) {
	perror("close");
	rc = -1;
}
```

Every `write()` returned as soon as the kernel had copied the record into its own memory.
`fsync()` returns when the disk has it.
A database that reports success and loses the records in a power cut a second later has not kept its promise, and this one call, once, at the end, is the least it can do; what it costs to do it after every record is in `FURTHER.md`.

### Where the time goes

| Version | Time, 2,000 adds and 2,000 finds |
| --- | --- |
| In memory, the skeleton | 0.002 s |
| In the file, this solution | 0.17 s |

```console
strace -c -f ./db data.db commands-*.txt
```

| Call | Count |
| --- | --- |
| `read` | 1,199,568 |
| `lseek` | 4,001 |
| `write` | 2,001 |
| `fsync` | 1 |

The adds are the 2,000 writes, and they are not the cost.
A find reads the records before the one it wants one system call at a time, six hundred on average, and 2,000 finds make 1.2 million reads.
The comparison in memory took a nanosecond per record; a system call takes a hundred times that.

It is the first demo again: `xxd_syscall`, with 36 bytes for each call in the place of sixteen.
The cure is the same, more bytes per call, and `FURTHER.md` reads 128 records at a time and is back at five milliseconds.

## References

* `man 2 open`, `man 2 lseek`, `man 2 read`, `man 2 write`, `man 2 fsync`
* `man 1 od`, `man 1 xxd`
* Lecture 09, part 05: one channel, one file pointer; `dup()` and `fork()` share it, and so do threads.
* Session 07, `bonus-synchronized-db`: the same database in memory.
