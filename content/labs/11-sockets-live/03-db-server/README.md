# Exercise 03: The Database over TCP

**Tools:** GCC, Make, nc, od

**Directory**: `03-db-server/`

## Goal

Serve the in-memory database of [session 07](../../07-parallel-live/bonus-synchronized-db) and [session 09](../../09-io-interface-live/04-persistent-db) over TCP, to several clients at the same time.
After this exercise you will be able to protect data that the threads of a server share, and save it to a file so that a crash cannot destroy what was saved before.

## Background

A client sends commands, one per line, and gets one line back for each:

| Command | Reply |
| --- | --- |
| `PUT <id> <name>` | `OK` |
| `GET <id>` | `OK <name>`, or `NOT_FOUND` |
| `DELETE <id>` | `OK`, or `NOT_FOUND` |
| `COMMIT` | `OK <count> records`, or `ERROR <reason>` |
| `QUIT` | `OK bye`, then the server closes the connection |

Anything else gets `ERROR bad command`.

A TCP connection carries a stream of bytes, and keeps no borders between what the client sent with one `send()` and the next.
A command can arrive in two pieces, and two commands can arrive together.
The newline is what separates the commands: `connection()` reads with `fgets()` on the socket, which collects the bytes up to the newline, from as many `recv()` calls as it takes.

`COMMIT` writes the records to the file in the format of session 09: 36 bytes each, an `int` and a name of 32 characters.
At startup, the server loads the file, if there is one.

## Your Task

Complete the TODOs in `db.c` and `db_server.c`.

1. **Lock the database** in `db_get()`, `db_put()` and `db_delete()`.
1. **Make `COMMIT` safe**: write a temporary file, `fsync()` it, and `rename()` it over the old one.
1. **Add `PUT` and `DELETE`** to `run_command()`.
1. **Start a thread** for each connection, as in exercise 02.

## Build & Run

```console
make
./db_server 5000 data.db
```

and, in a second terminal:

```console
nc localhost 5000
```

## Check Your Work

* Try every command, and commands with missing or extra words.
* After `COMMIT`, look at the file with `od -A d -t d4 -N 4 data.db` and `od -A d -c data.db | head`, and check its size.
* Stop the server and start it again: what was committed is back, and what was not is gone.
* Send a command in two pieces, then two commands at once: `(printf 'PU'; sleep 1; printf 'T 5 x\nGET 5\n') | nc -N localhost 5000`.
* Four clients at once, a thousand `PUT` commands each, then a `COMMIT`:

  ```console
  for c in 1 2 3 4; do seq 1000 | sed "s/.*/PUT $c& n$c/" | nc -N localhost 5000 > /dev/null & done; wait
  echo COMMIT | nc -N localhost 5000
  ```

  Try it without the locks of TODO 1 as well, a few times.
* Make `COMMIT` fail: start the server on `db/data.db`, commit once, run `chmod a-w db`, change a record and commit again.
  The reply is an error, and `db/data.db` still holds what the first `COMMIT` wrote.
  Run `chmod u+w db` afterwards.
* Discuss with the teaching assistant: what is on the disk if the machine loses power during a `COMMIT`, with your version and with the one in the skeleton?
