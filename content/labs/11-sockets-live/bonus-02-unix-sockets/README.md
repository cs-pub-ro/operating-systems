# Bonus 02: UNIX Sockets

**Tools:** GCC, Make, nc, ss

**Directory**: `bonus-02-unix-sockets/`

## Goal

Run the echo server on a UNIX socket as well as on TCP, and measure the difference.
After this exercise you will be able to use a socket whose address is a file name, and say what it costs and what it controls compared with TCP on the loopback address.

## Background

A UNIX socket, of the family `AF_UNIX`, connects two processes on the same machine.
Its address is a `struct sockaddr_un`, which holds a path of at most 107 characters.
`bind()` creates a file of type socket at that path, and a client connects to the path.

* No network protocol runs underneath: no packets, no checksums, no acknowledgements.
* The file has an owner and permissions: a client needs write permission on it to connect.
* The file stays after the server ends, as any file does.
  A server that finds it at startup gets `EADDRINUSE` from `bind()`, so it removes it first, and it removes it when it ends.

The server, `echo_server`, takes `tcp <port>` or `unix <path>`, and ends cleanly on Ctrl+C.
`pingpong` sends a small message, waits for the echo, and does it again, many times, then prints the time of one round trip.

## Your Task

Complete the TODOs in `echo_server.c` and `pingpong.c`.

1. **Write `listen_unix()`**, in `echo_server.c`.
1. **Remove the socket file** when the server ends.
1. **Write `connect_unix()`**, in `pingpong.c`.

## Build & Run

```console
make
./echo_server unix echo.sock
```

and, in a second terminal:

```console
./pingpong unix echo.sock
```

Then the same over TCP: `./echo_server tcp 5000` and `./pingpong tcp 5000`.

## Check Your Work

* `ls -l echo.sock` shows the type of the file, and `ss -xlp` the socket.
* `nc -U echo.sock` echoes what you type.
* Compare the time of a round trip over UNIX and over TCP, for 64 bytes and for 4096 bytes: `./pingpong unix echo.sock 20000 4096`.
  Run each a few times.
* Run `chmod 0 echo.sock` and connect again.
* Stop the server with Ctrl+C: the file is gone.
  Stop it with `kill -9`: the file is left.
  Start the server again, and connect to it.
* Discuss with the teaching assistant: which of the servers in this session could use a UNIX socket, and what would they lose?
