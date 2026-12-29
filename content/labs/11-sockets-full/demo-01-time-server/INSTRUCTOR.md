# Instructor Notes: A Server That Tells the Time

## Purpose

The four calls of a server, written once, slowly, with the students watching.
Every task after this one starts from them, and from demo 02 on `listen_tcp()` is given.
What students need from the demo is which socket is which, and where a connection is before `accept()` takes it.

## Sequencing

About twelve minutes.

1. `make; ./time_server`: the skeleton stops with *no socket yet*.
1. TODOs 1 to 4, then run it again.
   It prints the port and waits in `pause()`.
   `ss -tlnp` in a second terminal shows it listening.
1. Before TODO 5: `nc localhost 5000` connects, although the server calls no `accept()`.
   `ss -tn` shows the connection established.
   The kernel completes the connections; `accept()` only takes them from the queue.
1. TODOs 5 and 6; connect with `nc`, type a few lines.
1. A second `nc` while the first is connected, and `ss -tn` and `ss -tln`: the bytes it sent wait in `Recv-Q`, and the listening socket has `Recv-Q` 1.
1. If there is time: `htons()` taken out, and the restart with and without `SO_REUSEADDR`.

## Points to make

* **Two kinds of sockets.**
  The listening socket never carries data; `accept()` returns a new socket for each connection.
* **The kernel accepts the connection, not the program.**
  A server that is slow to call `accept()` still has clients connected.
* **Network byte order** for every address and port in a `struct sockaddr_in`.
* **`recv()` returning 0 is the end**, the same as `read()` on a pipe.

## Things students get wrong

* **No `htons()`**: the server listens on another port, and the client gets *Connection refused*.
* **`sizeof(addr)` passed to `accept()` instead of a pointer to a `socklen_t`.**
* **`accept()` on the wrong socket**, or reading from the listening socket.
* **Closing the listening socket after the first client.**

## Verified reference values

| Fact | Value |
| --- | --- |
| The first line a client gets | the time, `%Y-%m-%d %H:%M:%S`, 20 bytes with the newline |
| Second client while the first is connected | `ESTAB` with `Recv-Q` 7 for `second\n`; `LISTEN` with `Recv-Q` 1, `Send-Q` 10 |
| Without `htons()`, port 5000 | `ss -tln` shows port 34835 |
| Restart after the server was stopped with a client connected, without `SO_REUSEADDR` | `bind: Address already in use`; the old connection is in `TIME-WAIT` |
| The same with `SO_REUSEADDR` | the restart works |
| `make test` | six checks, `PASSED` |

## Practical notes

* `nc` without `-N` keeps the connection open after the end of its input; with `-N` it closes its side.
* The restart without `SO_REUSEADDR` needs the server stopped while a client is connected, then the client closed; the `TIME-WAIT` lasts a minute, so try the second variant on another port.
* Port 5000 can be taken on a student's own machine; every server takes the port as its argument.
