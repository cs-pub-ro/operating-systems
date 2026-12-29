# Session 11: Socket IPC - Full Contents

This directory holds the complete version of session 11: reference solutions, full explanations, the reference output of the commands the exercises ask for, and a test script for every task.

Use it after the live session for a full view of the solutions and the reasoning behind them.
The corresponding directory used during the session, with skeletons and task descriptions, is [`11-sockets-live/`](../11-sockets-live).

## Learning objectives

By the end of this session you should be able to:

* Write a TCP server that listens on a port and serves the connections it accepts, and restart it at once with `SO_REUSEADDR`.
* Explain why the port and the address go through `htons()` and `htonl()`.
* Send a buffer completely, with `send()` in a loop, and handle `EINTR` in `send()` and `recv()`.
* Tell from `recv()` that a client has closed the connection, and keep a server running when a client leaves, with `MSG_NOSIGNAL`.
* Serve several clients at once with a thread for each, give each thread its socket without a race, and release what each thread holds.
* Read commands of one line each from a stream, which keeps no borders between messages.
* Protect the data that the threads of a server share with a mutex, and save it to a file so that a crash does not destroy the old copy.
* Look at the sockets of a machine with `ss`, and test a server with `nc`.

## Prerequisites and required tools

* Lecture 11, for the vocabulary: socket, address and port, connection, listening socket.
* Session 07: threads and mutexes.
* Session 09: `read()`, `write()` and their return values; the database file of `04-persistent-db`.
* Session 10: `SIGPIPE`, and a `write()` that writes fewer bytes than asked.
* A Linux environment with `gcc`, `make`, `nc` (OpenBSD netcat, package `netcat-openbsd`), `ss`, `strace`, `cmp` and `od` installed.

## Contents

| Task | Type | Objective |
| --- | --- | --- |
| [`demo-01-time-server`](demo-01-time-server) | Demo | `socket()`, `SO_REUSEADDR`, `bind()`, `listen()`, `accept()`; network byte order; a connection that waits in the queue before `accept()`. |
| [`demo-02-time-threads`](demo-02-time-threads) | Demo | A thread for each connection; the argument of the thread and its race; `SIGPIPE` and `MSG_NOSIGNAL`; `pthread_detach()`. |
| [`01-echo-server`](01-echo-server) | Core | `send()` in a loop, `recv()` until 0; `EINTR` and partial sends, provoked with `SIGUSR1`. |
| [`02-echo-threads`](02-echo-threads) | Core | The echo server with threads; a counter shared by all of them; the socket and the memory each thread releases. |
| [`03-db-server`](03-db-server) | Core | The database of sessions 07 and 09 over TCP: lines read from a stream, one mutex, a `COMMIT` through a temporary file and `rename()`. |
| [`bonus-01-mini-nc`](bonus-01-mini-nc) | Bonus | A client: `getaddrinfo()` and its list, `poll()` on two descriptors, `shutdown()`. |
| [`bonus-02-unix-sockets`](bonus-02-unix-sockets) | Bonus | `AF_UNIX`: the socket file, its permissions and its removal; a round trip timed against TCP. |
| [`bonus-03-rwlock-db`](bonus-03-rwlock-db) | Bonus | `pthread_rwlock_t` in the database server: readers in parallel, writers that starve, and the measurements. |

Each task directory contains:

* `README.md`: the tutorial: goal, background, how to build and run, and what the results mean.
* `FURTHER.md`: optional extensions and discussion points, with answers (the exercises and the bonuses, not the demos).
* `INSTRUCTOR.md`: notes for whoever runs the session.
* `prompt.txt`: the note the exercise was written from.
* `test.sh`, run by `make test`: the program checked through its sockets, with bash's `/dev/tcp`, `nc`, `cmp` and `od`; the servers are started on port 0, and the test reads the port they print.

## The through-line of the session

A server has a listening socket, which only takes connections, and a socket for each connection, which carries the data.
Each task either sets up that arrangement, or does something on one of the connections.

1. **`demo-01-time-server`** makes the four calls of a server.
   The kernel completes a connection before `accept()` takes it, so a client can connect and send to a server that is busy elsewhere.
1. **`demo-02-time-threads`** gives each connection a thread.
   The socket is handed to the thread in memory of its own, a client that leaves must not end the process, and a thread that nobody joins is detached.
1. **`01-echo-server`** is about what the calls return.
   `send()` takes fewer bytes than asked when the buffers are full, a signal interrupts both calls, and `recv()` returns 0 at the end.
1. **`02-echo-threads`** puts exercise 01 in threads: only the counter is shared, and each thread releases its socket.
1. **`03-db-server`** adds a protocol, a shared structure and a file.
   The stream has to be cut into lines, the structure needs a lock, and the file is replaced in one step.
1. **`bonus-01-mini-nc`** is the other side: a client that resolves a name, waits on two descriptors, and ends one direction of the connection.
1. **`bonus-02-unix-sockets`** changes the family: the address is a file, with an owner, and a round trip costs a third of TCP's.
1. **`bonus-03-rwlock-db`** changes the lock: readers in parallel, at the cost of the writers.

Three questions carry the session, and are worth asking of every task: **which socket is this, the listening one or a connection**, **what does this call return when the other side is slow, gone, or a signal comes**, and **what does the server have left after the client leaves**.

The servers here use a thread for each connection.
A pool of workers, and servers that wait on many sockets in one thread, are in lecture 11, part 05.
