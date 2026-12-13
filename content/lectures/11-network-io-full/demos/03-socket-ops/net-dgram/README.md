# Demo: A Request and a Reply, through a Datagram Network Socket

The same exchange once more, with datagram sockets: no connection is set up, and the server has one socket for all its clients.

## Goal

See that a datagram server needs only `socket()` and `bind()`, that it learns who sent each message from `recvfrom()`, and that a client is not told when no server is there.

## Background

A datagram socket sends separate messages.
`sendto()` takes the address the message is for, and `recvfrom()` fills in the address it came from.
There is no `listen()`, no `accept()` and no `connect()`.

The server binds a socket to port 4242 and calls `recvfrom()` in a loop.
It sends each reply to the address the request came from.

The client creates a socket and sends its request to `127.0.0.1:4242`, or to another IP address given as an argument.
It sets a limit of two seconds on the wait for the reply, with the option `SO_RCVTIMEO`.

A datagram network socket uses UDP, and tools print it as `UDP`.

## Build and run

Two terminals, in this directory.

```console
make
./server                 # first terminal
ss -lunp 'sport = :4242'
./client                 # second terminal, twice
```

Then stop the server with `Ctrl+C` and run `./client` again.

## Results and explanations

```text
$ ./server
[server] socket(AF_INET, SOCK_DGRAM) = 3
[server] bind(3, 0.0.0.0:4242) done
[server] recvfrom(3) ...
[server] recvfrom(3) = 7: gogogo, from 127.0.0.1:47178
[server] sendto(3) = 7: GOGOGO, to 127.0.0.1:47178
[server] recvfrom(3) ...
[server] recvfrom(3) = 7: gogogo, from 127.0.0.1:40912
[server] sendto(3) = 7: GOGOGO, to 127.0.0.1:40912
[server] recvfrom(3) ...
```

```text
$ ./client
[client] socket(AF_INET, SOCK_DGRAM) = 3
[client] sendto(3, 127.0.0.1:4242) = 7: gogogo
[client] recvfrom(3) = 7: GOGOGO
```

**The server has one socket.**
Both clients were served through descriptor 3, and no other descriptor was created.

```text
$ ss -lunp 'sport = :4242'
State  Recv-Q Send-Q Local Address:Port Peer Address:Port Process
UNCONN 0      0            0.0.0.0:4242      0.0.0.0:*     users:(("server",pid=456536,fd=3))
```

Its state is `UNCONN`, not connected, and it stays that way.

**The address comes with each message.**
The two requests came from ports 47178 and 40912, and the server sent each reply to the port its request came from.
Without that address it would have no way to answer.

**With no server, the client's `sendto()` still succeeds.**

```text
$ ./client
[client] socket(AF_INET, SOCK_DGRAM) = 3
[client] sendto(3, 127.0.0.1:4242) = 7: gogogo
[client] recvfrom(3) = -1: Resource temporarily unavailable
```

The 7 means that the message was handed to the kernel.
Nobody received it, and the client found out only because it stopped waiting after two seconds; the error is how a call reports that its time limit passed.
Without the limit it would wait for ever.

## Going further

* Remove the `setsockopt(SO_RCVTIMEO)` from the client and run it with no server.
  How would a real client decide that the request was lost?
* Start the server after the client has sent its request and is still waiting.
  Does the request arrive? Compare with what a pipe or a stream socket does with data sent before the reader is ready.
* Send a request with `nc -u localhost 4242`.
* Send two requests from one client before reading any reply, and print the replies.
  On the loopback address they come back in order; what could happen on a real network?
* Call `connect()` on the client's datagram socket, then use `send()` and `recv()`.
  No connection is made; what does `connect()` do for a datagram socket? `man 2 connect` says.

## References

* `man 7 udp`
* `man 2 sendto`, `man 2 recvfrom`
* `man 7 socket`, under `SO_RCVTIMEO`
