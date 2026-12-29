# Session 11: Socket IPC

In session 10 your programs talked to programs that they had started themselves, through pipes.
In this session they talk to programs they are not related to, on the same machine or on another one, through sockets.

* Writing a TCP server: `socket()`, `bind()`, `listen()`, `accept()`.
* Sending and receiving on a connection, and what `send()` and `recv()` return.
* Serving several clients at the same time, with a thread for each.
* Putting the database of sessions 07 and 09 behind a TCP port.
* Writing a client: `getaddrinfo()`, `connect()`, `poll()`, `shutdown()`.
* UNIX sockets, whose address is a file name.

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

Check that your system has all it needs for the lab, by downloading and running the [`check-prerequisites.sh` script](https://github.com/cs-pub-ro/operating-systems/blob/main/scripts/check-prerequisites.sh):

```console
wget http://raw.githubusercontent.com/cs-pub-ro/operating-systems/refs/heads/main/scripts/check-prerequisites.sh
chmod a+x check-prerequisites.sh
./check-prerequisites.sh
```

The script installs nothing.
It reports what is missing and prints the command that installs it on your distribution.

If something is missing, be sure to install and configure it.

## Getting the lab archive

Download [`11-sockets.zip`](https://github.com/cs-pub-ro/operating-systems/raw/lab-archives/11-sockets.zip), then unzip it and change into the directory it creates:

```console
wget https://github.com/cs-pub-ro/operating-systems/raw/lab-archives/11-sockets.zip
unzip 11-sockets.zip
cd 11-sockets/
```

Work inside that directory for the rest of the session.

## Task order

The two demos come first, solved together with the teaching assistant.
The core exercises are then solved individually or in teams, in the numeric order shown.
The bonus exercises are optional: start them if you finish the core exercises, or take them home.

| Order | Task | Type | Objective |
| --- | --- | --- | --- |
| 1 | [`demo-01-time-server`](demo-01-time-server) | Demo | A server that tells the time: the calls of a TCP server, one client at a time. |
| 2 | [`demo-02-time-threads`](demo-02-time-threads) | Demo | The time, once a second, to several clients at once, with a thread for each. |
| 3 | [`01-echo-server`](01-echo-server) | Core | An echo server: a complete `send()`, the end of a connection, signals that interrupt both calls. |
| 4 | [`02-echo-threads`](02-echo-threads) | Core | The echo server with a thread for each client, and nothing left behind when they leave. |
| 5 | [`03-db-server`](03-db-server) | Core | The database of sessions 07 and 09 over TCP: commands of one line, a mutex, a `COMMIT` that a crash cannot spoil. |
| 6 | [`bonus-01-mini-nc`](bonus-01-mini-nc) | Bonus | A client like `nc`: `getaddrinfo()`, `connect()`, `poll()`, `shutdown()`. |
| 7 | [`bonus-02-unix-sockets`](bonus-02-unix-sockets) | Bonus | The echo server on a UNIX socket, and its speed compared with TCP. |
| 8 | [`bonus-03-rwlock-db`](bonus-03-rwlock-db) | Bonus | The database server with a read-write lock: readers in parallel, and writers that wait. |

A server has two kinds of sockets.
The listening socket only takes connections.
`accept()` returns a new socket for each connection, and the data goes through that one.

The servers listen on port 5000 unless you give them another port.
Three things to do in every task, once your program works:

* **Connect with `nc`.**
  `nc localhost 5000` sends what you type and prints what comes back.
  With `-N`, it closes its side of the connection at the end of its input: `printf 'hello\n' | nc -N localhost 5000`.
* **Look at the sockets.**
  `ss -tlnp` lists the TCP sockets that listen, and `ss -tnp` the connections, with the process that holds each.
* **Make the client leave.**
  End `nc` with Ctrl+C while the server talks to it, and check that the server goes on.

Each exercise directory has a `README.md` with the task itself.
Where there is also a `FURTHER.md`, it holds optional extensions and questions to dig into once the task is done.
