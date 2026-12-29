# Instructor Notes: The Database over TCP

## Purpose

The main exercise of the session, and the one that joins the course's threads to its files: the database of sessions 07 and 09, its mutex, its file, and the network in front of it.
The given code handles the parts that are not new: the threads' reading of lines, the parsing of `GET`, `COMMIT` and `QUIT`, `db_load()`.

## Expected answers

* **TODO 1**: `pthread_mutex_lock()` before `find()` and `pthread_mutex_unlock()` before each return, in the three functions.
* **TODO 2**: the commit through `data.db.tmp`: lock, `open()`, `write_all()`, `fsync()`, `close()`, `rename()`, unlock, and the error path that keeps `errno`.
* **TODO 3**: the `sscanf()` of `PUT` with `%31s` and the trailing `%c`, and of `DELETE`, in the way of `GET`.
* **TODO 4**: the thread, as in exercise 02.

## Sequencing

Introduce it with the table of commands and one `nc` session against the reference.
Then explain, on the board, why `fgets()` on the socket is needed: draw `PU` and `T 5 x\nGET 5\n` arriving as two pieces.
The students do not write the line reading, but they have to know why it is there.

## Things students get wrong

* **An early `return` that skips the unlock**, in `db_get()` or `db_delete()`: the next client waits for ever.
  `gdb -p` or `thread apply all bt` shows every thread in `pthread_mutex_lock`.
* **The lock taken in `run_command()`** around the calls, and again inside them: a deadlock, since the mutex is not recursive.
* **`rename()` before `close()`**, or `fsync()` left out: correct in every test, wrong when the machine loses power.
* **`errno` read after `unlink()`** in the error path: the reply names the wrong error.
* **`%s` without a width**: a long name overflows `name`.
* **Tests run without the locks once, with no crash, and taken as proof.**
  The four-client check crashed the server five times out of five here, but on a VM with 2 processors it may need a few runs.

## Verified reference values

| Fact | Value |
| --- | --- |
| The session of the full README | `OK`, `OK`, `OK alice`, `NOT_FOUND`, `OK`, `NOT_FOUND`, `ERROR bad command` twice, `OK 1 records`, `OK bye` |
| `data.db` after it | 36 bytes: the id 1, then `alice` and 27 zero bytes |
| Four clients with 1,000 `PUT` each, then `COMMIT` | `OK 4000 records` |
| The same without the locks | the server aborts: `realloc(): invalid next size`, 5 runs of 5 |
| `COMMIT` in a directory without write permission | `ERROR Permission denied`, the old file unchanged |
| `printf 'GET 1' \| nc -N localhost 5000` | the reply comes: the line is ended by the end of the input |
| `COMMIT` of 50,000 records, NVMe disk | 8 to 16 ms with `fsync()`, 7 to 8 ms without |
| `make test` | twelve checks, `PASSED` |

## Practical notes

* `data.db` is written in the current directory; `make clean` does not remove it, `.gitignore` ignores it.
* The `chmod a-w db` check needs a directory of its own, `db/`; with `chmod a-w .` the student cannot even save files in the task directory until they undo it.
* Root ignores the permissions, so the check does nothing in a container run as root.
