# Instructor Notes: Session 09 — The I/O Interface. File I/O

Notes for preparing and running the session.
Per-task notes are in `INSTRUCTOR.md` inside each task directory.

## Shape of the session

Two demos, four core exercises, four bonuses.
These are ordinary programming exercises, not challenges: there is no flag and no prebuilt executable, and every task is checked against the system's own tool.

The first demo is the map of the session, three interfaces and one result, and is the one to protect.
The second is short, and is the preparation for `02-tac` and `03-tail`.
The two together should take about a third of the session.

## The through-line

1. **`demo-01-xxd`** — one hex dump with `fread()`/`fwrite()`, with `read()`/`write()`, and with `mmap()`; the same bytes, and system call counts three orders of magnitude apart.
1. **`demo-02-xxd-range`** — the file pointer set by the program: `fseek()`, `ftell()`, and the `lseek()` in `strace`.
1. **`01-copy-file`** — the read-write loop alone; the short last block; `ferror()`; `fclose()` that fails.
1. **`02-tac`** — the size of a file from the pointer; all of it in memory.
1. **`03-tail`** — blocks read backwards from the end; the cost does not depend on the size of the file.
1. **`04-persistent-db`** — records in a file; `lseek()` as an index; the pointer as shared state under the lock.
1. **`bonus-01-tr`** — the loop with system calls; flags and mode of `open()`; the partial write.
1. **`bonus-02-tr-in-place`** — the inode as the identity of a file; `O_RDWR` and one pointer for reading and writing.
1. **`bonus-03-ls`** — `readdir()` and `lstat()`; metadata.
1. **`bonus-04-password`** — `ioctl()` on a terminal, and state that has to be put back.

## The skeletons are nearly empty

Unlike sessions 07 and 08, most programs here do nothing until they are written.
The skeletons check the arguments, describe each step in a `TODO` comment, and build without warnings; the variables, the calls and the checks are the students'.
This is deliberate: declaring a `FILE *`, choosing the type that holds the result of `read()`, and deciding what to close on which way out are the content of the session.

The exceptions are `04-persistent-db`, whose skeleton is the working in-memory database of session 07, `bonus-03-ls`, which prints one line for the directory itself, and `bonus-04-password`, which works with the echo on.

Expect the first exercise to take longer than its size suggests, for that reason.

## Three habits

The live session page names them, and they are worth enforcing at every desk.

* **Every call checked.**
  Ask "what if this fails?" at each `fopen()`, `open()`, `malloc()`, `lseek()` and `fclose()`; `./copy nothing out`, `./copy copy.c /dev/full` and `cat file | ./tac /dev/stdin` are quick ways to make one fail.
* **`cmp` against the real tool**, not a look at the screen.
  A copy padded to a multiple of 4,096 bytes looks right in a terminal.
* **`strace -c`** on every program once it works.
  The counts are the measurable part of the session.

## The bugs the session is built around

* **Size and count swapped in `fread()`** — the return value is then 0 or 1, and the last, short block is lost.
* **Writing the size of the buffer and not what was read** — every output a multiple of the buffer size; in the hex dump, garbage on the last line.
* **`while (!feof(f))`** — one iteration too many, and no end on a read error.
* **String functions on file data** (`fgets()`, `strlen()`, `%s`) — right on text, wrong at the first zero byte of a binary.
* **`O_CREAT` without a mode** — permissions taken from whatever was on the stack; the second run fails with *Permission denied*.
* **`fclose()` unchecked** — a small file copied to `/dev/full` "succeeds".
* **No seek back after finding the size** (`02-tac`) — a read of zero bytes.
* **The newline that ends the file counted as a line** (`02-tac`, `03-tail`) — an empty line at the top, or one line too few.
* **An offset below zero** (`03-tail`) — *Invalid argument* on every file smaller than a block.
* **`O_TRUNC` on the database** — a database that forgets, which is what the skeleton did, so it can go unnoticed.
* **The lock dropped from `db_find()`**, "since it only reads" — a few dozen finds of 2,000 succeed; the file pointer is the shared variable.
* **The output opened before the two paths are compared** (`bonus-02-tr-in-place`) — the input is already empty.
* **A bare `d_name` given to `lstat()`** (`bonus-03-ls`) — works only in the current directory.
* **A terminal left without echo** (`bonus-04-password`) — `stty echo`, typed blind.

## Timing and pacing

The four core exercises fit a session for a group that is at ease with C; a slower group finishes three.
`01-copy-file` is short and should be finished by everybody.
`03-tail` is the hardest of the four, because of the offsets, and `04-persistent-db` is the one that connects to the lectures on concurrency.
A group that is slow at `03-tail` should leave its last checks and move on to `04-persistent-db` rather than end the session without it; its four pieces of I/O are a few lines each.

If the demos ran long, cut the mapped variant of the first demo down to reading the given code and running it, and keep the table of system calls.
The second demo should not go below "seek to the end, `ftell()`, one `strace`".

The bonuses are independent of one another, except that `bonus-02-tr-in-place` starts from `bonus-01-tr`.
`bonus-03-ls` is the quickest to get working, `bonus-04-password` the one students talk about afterwards.

## Demonstrations worth the time

* **`strace -c` on the three hex dumps of a 16 MiB file**, side by side.
  The middle one takes three times as long as the other two, and the table says why.
* **`./xxd_range big.bin 1000000 16` under `strace -e trace=lseek,read`.**
  One `lseek()` to a multiple of 4,096 and two reads: the library seeks to the block and skips inside its buffer.
* **`./copy copy.c /dev/full` against `./copy big.bin /dev/full`.**
  The first fails at `fclose()`, the second at `fwrite()`; the buffer decides which.
* **`xxd data.db | head` after the database has run**, then the program run again.
  The names are readable in the file, and the second run starts with the records of the first.
* **The lock removed from `db_find()`**, for one run.
  Nothing crashes; the finds simply fail.
* **`stty -a < /dev/pts/N` before and during `./password`**, from a second terminal, with the number that `tty` prints in the first.

## Verified reference values

Measured on Ubuntu 25.04, gcc 14.2, glibc 2.41, Linux 6.14, x86-64, an AMD Ryzen 9 9900X with 24 hardware threads, on an NVMe disk with ext4.

| Fact | Value |
| --- | --- |
| The dump of a 16 MiB file | 71,303,168 bytes |
| `xxd_stdio`, 16 MiB | 4,098 `read`, 17,408 `write`, 0.13 s |
| `xxd_syscall`, 16 MiB | 1,048,578 `read`, 1,048,576 `write`, 0.39 s |
| `xxd_mmap`, 16 MiB | 1 `read` (the loader's), 0 `write`, 0.13 s |
| `./xxd_range big.bin 1000000 16` | `lseek(3, 999424, SEEK_SET)`, then reads of 576 and 4,096 bytes |
| `./copy`, 16 MiB, 4,096-byte buffer | 4,098 `read`, 4,097 `write`, 0.006 s |
| `./copy` with a 1-byte buffer | the same system calls, 0.15 s |
| `./copy` with a 1 MiB buffer | 18 `read`, 32 `write` |
| `./tac big.txt`, 38,888,896 bytes | 4 `read`, 2 `lseek`, 9,495 `write` |
| `./tail 3 big.txt` | 3 `lseek`, 3 `read`, 1 `write` |
| `./db`, 4 files of 500 commands | 1,000 records; 0.17 s, against 0.002 s in memory |
| System calls of that run | 1,199,568 `read`, 4,001 `lseek`, 2,001 `write`, 1 `fsync` |
| `db_find()` without the lock | 46, 62 and 96 of 2,000 finds found, on three runs |
| `fsync()` after every add | 10.3 s |
| Two `./db` processes on one file, 4 files each | 1,000 records where 2,000 were added; 2,000 with `O_APPEND` |

The absolute times will differ on every machine, and a great deal between a disk and a `tmpfs`; the counts should not differ much.

## Practical notes

* **Where the files are.**
  `/tmp` is a `tmpfs` on many systems: `fsync()` costs nothing there, and the cost of durability in `04-persistent-db` does not show.
  Have students work in their home directory.
* **Disk.**
  The large inputs are generated, 16 MiB and 39 MiB, and their hex dumps are 71 MiB each; `make clean` removes the programs and not the data, so remind students to delete `big.*` and `*.dump` at the end.
* **`strace -c` slows the program several times over.**
  Time without it, count with it.
* **The database file is binary and belongs to the machine that wrote it**: the layout of `struct record`, with its padding, is the format.
  `check_db.sh` reads it with `od`, and is given to students.
* **Shells.**
  `bash` repairs the terminal after a program killed by a signal, which hides the missing restore in `bonus-04-password`; `sh` does not.
* **Sessions 03 and 07 hold code that students may reuse**: the reverse walk of `04-reverse-lines` and the database.
  Both are welcome; the I/O is what is asked for here.
