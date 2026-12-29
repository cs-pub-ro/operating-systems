# Instructor Notes: Session 11, Socket IPC

Notes for preparing and running the session.
Per-task notes are in `INSTRUCTOR.md` inside each task directory.

## Shape of the session

Two demos, three core exercises, three bonuses.
These are ordinary programming exercises, checked with `nc` and with test scripts that talk to the servers through their sockets.
The core is three servers that build on each other: echo, echo with threads, the database of sessions 07 and 09.

The demos and the core exercises are sized to fit in 80 to 90 minutes.
To keep to that, the skeletons give everything that is not about sockets, threads or the file: argument parsing, the signal handling, the reading of lines, `db_load()`.

## The through-line

1. **`demo-01-time-server`**: `socket()`, `SO_REUSEADDR`, `bind()`, `listen()`, `accept()`; `htons()`; the queue before `accept()`.
1. **`demo-02-time-threads`**: a thread for each connection; the argument; `SIGPIPE`; `pthread_detach()`.
1. **`01-echo-server`**: `send()` in a loop; `recv()` returning 0; `EINTR` and partial sends with `SIGUSR1`.
1. **`02-echo-threads`**: threads; the shared counter; `close()` and `free()` in the thread.
1. **`03-db-server`**: lines from a stream; one mutex; a `COMMIT` through `rename()`.
1. **`bonus-01-mini-nc`**: `getaddrinfo()`; `poll()`; `shutdown()`.
1. **`bonus-02-unix-sockets`**: `AF_UNIX`; the socket file; UNIX against TCP.
1. **`bonus-03-rwlock-db`**: `pthread_rwlock_t`; starvation.

## Timing and pacing

Estimates, for a group that finished session 10's core exercises:

| Task | Minutes |
| --- | --- |
| `demo-01-time-server` | 12 |
| `demo-02-time-threads` | 15 |
| `01-echo-server` | 20 |
| `02-echo-threads` | 10 |
| `03-db-server` | 25 |

That is 82 minutes.
The first demo is the one to keep short: the calls are on the slides of lecture 11, and what students need from it is the queue before `accept()`, shown with `ss`.
The second demo is the one to protect: run the `SIGPIPE` crash live, from the skeleton as given.

What to cut for a slow group, in this order:

1. The restart with and without `SO_REUSEADDR`, and the server without `htons()`, at the end of the first demo.
1. The check of `01-echo-server` with `strace` and `sleep 10`; keep the one with `SIGUSR1` on an idle client.
1. `02-echo-threads`: tell the group to do its TODOs directly in `03-db-server`, which has the same thread code.

Do not cut `03-db-server`.
It is where the session meets sessions 07 and 09, and it is the exercise students remember.

The bonuses are independent of each other; `bonus-03-rwlock-db` starts from the student's own `03-db-server`.

## The skeletons give different things

| Task | Given | Left to write |
| --- | --- | --- |
| `demo-01-time-server` | the port, the time, the printing of the client's address | the six calls and the read loop |
| `demo-02-time-threads` | `listen_tcp()`, the accept loop, `serve()` | the argument, the thread, `pthread_detach()`, `free()`, `MSG_NOSIGNAL` |
| `01-echo-server` | `listen_tcp()`, the `SIGUSR1` handling, the accept loop | `send_all()`, `serve()` |
| `02-echo-threads` | exercise 01's frame, `connection()` without its cleanup | the two functions copied, `_Atomic`, `free()` and `close()`, the thread |
| `03-db-server` | the reading of lines, `GET`, `COMMIT`, `QUIT`, `db_load()`, `send_all()` | the locks, the safe `COMMIT`, `PUT` and `DELETE`, the thread |
| `bonus-01-mini-nc` | `write_all()`, the `getaddrinfo()` call | the loop over the addresses, `poll()`, `shutdown()` |
| `bonus-02-unix-sockets` | the TCP side, `serve()`, the signals, the timing client | `listen_unix()`, the `unlink()` at the end, `connect_unix()` |
| `bonus-03-rwlock-db` | `db_bench` | the change of lock, in the student's copy of exercise 03 |

Every skeleton builds without warnings and runs: the demos as a server that does part of the job, the exercises with stubs that work badly (one `send()`, a line that says the server does not echo yet, a `COMMIT` that writes over the file).
`bonus-03-rwlock-db` builds once the files of exercise 03 are copied in.
The `-full/` solutions build with `-Wall -Wextra -Werror` under `-std=c11 -D_POSIX_C_SOURCE=200809L`.

## Three checks that come back

They are named on the live session page, and are worth asking for at every desk.

* **`nc`**, with `-N` when the input comes from a file or a pipe.
* **`ss -tlnp` and `ss -tnp`.**
  The answer to "the client cannot connect" is usually in the first, and to "the server does not answer" in the second, in `Recv-Q`.
* **A client that leaves in the middle.**
  The server must go on; a server that dies with status 141 is missing `MSG_NOSIGNAL`.

## The bugs the session is built around

* **No `htons()`** (`demo-01-time-server`): the server listens on another port.
* **No `SO_REUSEADDR`**: the restart fails for a minute after a server is stopped with a client connected.
* **`&fd` as the argument of the thread**: two threads on one socket, one socket with none.
* **No `MSG_NOSIGNAL`** (`demo-02-time-threads`): a client that leaves ends the server, with all its clients.
* **One `send()` without a loop** (`01-echo-server`): bytes lost when the buffers are full.
* **`EINTR` treated as an error**: the connection closed by a signal that only asked for a report.
* **No `close()` or no `pthread_detach()` in a thread** (`02-echo-threads`): a socket, or a stack, lost for each client.
* **A `recv()` taken for a message** (`03-db-server`): a command that arrives in two pieces is not understood.
* **No lock** (`03-db-server`): `realloc(): invalid next size`, and the server aborts.
* **A `COMMIT` that writes over the file**: a crash in the middle leaves half a database.
* **`close()` instead of `shutdown()`** (`bonus-01-mini-nc`): the end of the reply is lost.
* **Readers that never leave room** (`bonus-03-rwlock-db`): a `PUT` waits tens of milliseconds.

## Demonstrations worth the time

* **`nc` connecting before `accept()`**, in the first demo before TODO 5, and `ss -tn` showing the connection established.
* **A second client waiting**, with `ss`: its bytes in `Recv-Q`, and `Recv-Q` 1 on the listening socket.
* **The skeleton of the second demo** killed by a client that leaves: status 141.
* **The race of `&fd`**, with `kill -STOP` and three queued connections (`demo-02-time-threads/INSTRUCTOR.md`).
* **`03-db-server` without the locks**, four clients at once: `realloc(): invalid next size`.
* **`./pingpong`** over UNIX and over TCP, for whoever reaches the second bonus, or for everybody at the end.

## Verified reference values

Measured on Ubuntu 24.04, gcc 13.3, glibc 2.39, Linux 7.0, x86-64, 22 processors, with OpenBSD netcat 1.226 and `ss` from iproute2 6.1.

| Fact | Value |
| --- | --- |
| A second client while the first is connected (`demo-01-time-server`) | `ESTAB` with `Recv-Q` 7; `LISTEN` with `Recv-Q` 1, `Send-Q` 10 |
| No `htons()`, port 5000 | the server on port 34835 |
| Restart without `SO_REUSEADDR` | `bind: Address already in use`, old connection in `TIME-WAIT` |
| A client leaves the time server without `MSG_NOSIGNAL` | the server ends, status 141 |
| The same with it | `[thread] socket 4: Broken pipe`, a second or two later |
| `&fd`, three connections accepted in a row | threads on sockets 5, 6, 6, or 6, 6, 6 |
| `SIGUSR1` while the echo server waits in `send()` | a `send()` of 4,096 cut to 899, then two `EINTR`; the data intact |
| Echo server without `pthread_detach()`, 100 clients | `VmSize` 888 MB, against 76 MB |
| Database server without locks, 4 clients × 1,000 `PUT` | `realloc(): invalid next size`, 5 runs of 5 |
| `COMMIT` in a directory without write permission | `ERROR Permission denied`, the old file unchanged |
| Round trip of 64 bytes, UNIX / TCP | 7 µs / 20 µs |
| `GET` a second with 8 readers, mutex / read-write lock, 50,000 records | 13,532 / 98,842 |
| `PUT` with 8 readers, read-write lock | 17.2 ms on average, 90.5 ms at most; 0.2 ms with writers preferred |

## Practical notes

* **`nc` is OpenBSD netcat** (`netcat-openbsd`), in the VM's package list and in `check-prerequisites.sh`.
  Other versions take other options; `-N` and `-U` are the ones the session uses.
* **Port 5000** is the default of every server, and each takes another port as its argument.
  On a shared machine, students pick different ports.
* **A server left running** keeps its port: `ss -tlnp` names the process, and `pkill time_server` or the like ends it.
* **`strace -p` is refused** on Ubuntu, where `ptrace_scope` is 1; start the program under `strace` instead.
* **Two terminals**, or three, are needed for every task: one for the server, one or two for the clients.
* **The servers print to the terminal what they receive**; with binary data, their output goes to a file or to `/dev/null`.
