# Demo: A Request and a Reply, through a Unix Socket

A server and a client, started separately, that exchange a request and a reply through one pair of Unix sockets.

## Goal

See the calls each side makes to set up a connection, that the server talks to the client on a new socket returned by `accept()`, and that one socket carries both the request and the reply.

## Background

The server calls `socket()`, then `bind()` with the path `socket_channel`, then `listen()`, then `accept()` in a loop.
For each client it receives a request on the socket that `accept()` returned, sends the reply on the same socket and closes it.

The client calls `socket()` and `connect()` with the same path, sends `gogogo` and receives the reply.

This is the exchange of lecture 10's pipe and FIFO demos.
There it took two channels, one for each direction.

## Build and run

Two terminals, in this directory.

```console
make
./server            # first terminal
ls -l socket_channel
./client            # second terminal, as many times as you like
```

Stop the server with `Ctrl+C`.

## Results and explanations

The first terminal, before the client is started:

```text
$ ./server
[server] socket(AF_UNIX, SOCK_STREAM) = 3
[server] bind(3, "socket_channel") done
[server] listen(3) done
[server] accept(3) ...
```

The second terminal:

```text
$ ls -l socket_channel
srwxrwxr-x 1 student student 0 Dec 13 17:51 socket_channel
$ ./client
[client] socket(AF_UNIX, SOCK_STREAM) = 3
[client] connect(3, "socket_channel") done
[client] send(3) = 7: gogogo
[client] recv(3) = 7: GOGOGO
```

And the first terminal goes on:

```text
[server] accept(3) = 4
[server] recv(4) = 7: gogogo
[server] send(4) = 7: GOGOGO
[server] accept(3) ...
```

**`bind()` created the entry `socket_channel`.**
`ls -l` shows an `s` where a file has a `-`, and a size of 0.
The entry is the address of the server; the data never goes through the file system.

**The server stops at `accept()`** until a client connects.

**`accept(3)` returned 4.**
Descriptor 3 is the listening socket, and the server only ever passes it to `accept()`.
Descriptor 4 is a new socket, connected to this client, and the request and the reply go through it.
The server closes 4 after the reply, and the next client gets 4 again, the lowest free entry.

**The client uses one descriptor for both directions.**
It sent on 3 and received on 3.

| | Two FIFOs (lecture 10) | A pair of Unix sockets |
| --- | --- | --- |
| names in the file system | two | one |
| descriptors in the client | two | one |
| a second client at the same time | reads and writes the same two FIFOs, and the messages mix | gets a connection of its own |
| no server | `open()` waits | `connect()` fails at once |

With the server stopped, the path stays, and the client is refused.

```text
$ ./client
[client] socket(AF_UNIX, SOCK_STREAM) = 3
(client.c, 37): connect: Connection refused
```

With the path removed, the error is another.

```text
$ rm socket_channel
$ ./client
[client] socket(AF_UNIX, SOCK_STREAM) = 3
(client.c, 37): connect: No such file or directory
```

## Going further

* Comment out the `unlink()` in the server, run it, stop it and run it again.
  Which call fails, and why does every Unix socket server remove the path first?
* `chmod 600 socket_channel` while the server runs, and connect as another user.
  What decides who may connect to a Unix socket?
* Replace `send()` and `recv()` with `write()` and `read()`, in both programs.
* While the server waits, run `ss -xl | grep socket_channel` and `lsof -U -a -c server`.
* Make the client send two requests on the same connection, and the server answer both before it closes.

## References

* `man 7 unix`
* `man 2 bind`, `man 2 listen`, `man 2 accept`, `man 2 connect`
