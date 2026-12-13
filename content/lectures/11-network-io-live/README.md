# Session 11: Network I/O

The plan of the eleventh lecture, the demos run during it, and the points worth writing down.

This is the page used while the lecture is delivered.
The full version, with the same argument in prose, the diagrams, the reference output and the reading, is [`11-network-io-full/`](../11-network-io-full).

Lecture 10 connected two related processes on one machine with a pipe, in one direction.
This lecture is about sockets: channels that go both ways, between any two processes, on one machine or across a network.
It starts from a server that talks to three clients through one port, and ends with a server that serves a hundred at the same time.
It is the third lecture on I/O: lecture 09 was the interface and the file, lecture 10 was communication on one machine, and this one is sockets and the network.

## What the lecture answers

1. **How does one server talk to many clients through one port?**
   With one socket that waits for clients and one more socket for each client that connects.
1. **What is a socket, next to a pipe?**
   A file descriptor that leads to an address at each end and to two buffers; a pair of sockets carries data both ways.
1. **How does a process find a socket it did not inherit?**
   By an address: a path for a Unix socket, an IP address and a port for a network socket.
1. **Which calls set up a connection?**
   `socket()`, `bind()`, `listen()` and `accept()` in the server; `socket()` and `connect()` in the client.
1. **What do `send()` and `recv()` do?**
   They copy bytes to and from the buffers of the socket, and wait when the buffer is full or empty.
1. **How does a server serve many clients at the same time?**
   With several flows of execution: a thread or a process for each connection, or a pool of workers.

## Plan

| Part | Question | Demo | Figure |
| --- | --- | --- | --- |
| 00. Pitch | One port, three clients: how? | [`00-pitch/`](demos/00-pitch) | [the storyline](media/00-pitch/storyline.svg), [one port, four sockets](media/00-pitch/one-port.svg) |
| 01. Reminder: pipes and sockets | What is a socket made of? | [`01-reminder/`](demos/01-reminder) | [a pipe, and a pair of sockets](media/01-reminder/pipes-vs-sockets.svg), [from a descriptor to a socket](media/01-reminder/socket-structure.svg) |
| 02. Types of sockets | What names a socket, and what does the network cost? | [`02-socket-types/`](demos/02-socket-types) | [local and network](media/02-socket-types/local-vs-network.svg) |
| 03. Socket operations | Which calls make a connection? | [`03-socket-ops/`](demos/03-socket-ops) | [client and server](media/03-socket-ops/client-server.svg), [the calls](media/03-socket-ops/sequence.svg), [stream and datagram](media/03-socket-ops/stream-vs-datagram.svg) |
| 04. Socket buffers | When do `send()` and `recv()` wait? | [`04-socket-buffers/`](demos/04-socket-buffers) | [send and receive](media/04-socket-buffers/send-recv.svg), [full buffers](media/04-socket-buffers/full-buffers.svg) |
| 05. Multiple clients | How are many clients served at once? | [`05-multiple-clients/`](demos/05-multiple-clients) | [three ways to serve](media/05-multiple-clients/serving.svg) |
| 06. Conclusion | What should survive the week? | none | none |

## Storyline / Narrative

The lecture follows one thread from start to finish, and the figure below walks through it, station by station: [the storyline](media/00-pitch/storyline.svg).

1. **The hook:** a small server, one port, and three terminals that connect to it.
   One process created one socket, and its table shows four; how does it keep three conversations apart?
1. **Where we left off:** a pipe is one buffer, goes one way, and is shared only by inheritance, on one machine.
   Today all three limits go.
1. **Four buffers:** a socket has a buffer for sending and one for receiving.
   Two connected sockets make a channel that goes both ways, with one descriptor in each process.
1. **A name for a socket:** a process that is not your child finds your socket by a name.
   A path for a Unix socket, an IP address and a port for a network socket.
1. **Across the network:** the program changes one address, and the kernel sends the bytes through the networking stack.
   3 microseconds, 5 microseconds, 5 milliseconds.
1. **Server and client:** one starts first, takes a known address and waits.
   The others come when they need something.
1. **The calls:** `socket()`, `bind()`, `listen()`, `accept()` on one side; `socket()`, `connect()` on the other.
   Then `gogogo` goes one way and `GOGOGO` comes back, on the same descriptor.
1. **One socket for each client:** `accept()` returns a new socket every time.
   The first socket only waits for clients: three clients, four sockets.
1. **Or no connection:** a datagram socket sends separate messages, and the server has one socket for everybody.
   Nothing is promised: with no server, the send still succeeds.
1. **Full and empty:** `send()` returns when the bytes are in the buffer.
   Fill the buffer and the sender sleeps; empty it and the receiver sleeps; 0 means the other end has closed.
1. **Many clients at once:** a server asleep in `recv()` for one client cannot hear the next.
   One at a time, a thread each, or a pool of four: 2 seconds, 0.1 seconds, 0.5 seconds.
1. **What should survive the week:** a socket is a descriptor with an address at each end and two buffers.
   A server waits at an address and gets a new socket for each client.

## Points to capture

Ten things to have in your notes when you leave.

1. **A socket** is a file descriptor that leads to a structure in the kernel: family, type, an address at each end, a send buffer and a receive buffer.
1. **A pair of sockets** has four buffers and carries data both ways.
   A pipe has one buffer and one direction.
1. **Unix socket:** `AF_UNIX`, the address is a path, same machine, a copy in memory.
   **Network socket:** `AF_INET`, the address is an IP address and a port, any machine, through the networking stack.
1. **A connection** between network sockets is identified by four values: the IP address and port of each end.
   `127.0.0.1` is this machine.
1. **Server:** `socket()`, `bind()`, `listen()`, `accept()`.
   **Client:** `socket()`, `connect()`.
   Then both `send()` and `recv()`.
1. **`accept()` returns a new socket** for each client.
   The listening socket carries no data.
   N clients: N + 1 sockets.
1. **Stream socket** (`SOCK_STREAM`, TCP): a connection; bytes in order, none lost.
   **Datagram socket** (`SOCK_DGRAM`, UDP): no connection, one socket in the server, whole messages, no promise.
1. **`send()` waits when the send buffer is full; `recv()` waits when the receive buffer is empty.**
   `recv()` returns 0 when the other end has closed.
1. **A stream has no message borders:** `recv()` returns what is there, up to what was asked.
   Mark where a message ends, and receive in a loop.
1. **Many clients at once need many flows of execution:** a thread or a process for each connection, or a pool of workers that take connections from a queue.

## Demos

Each directory below holds the sources, the commands to run and the question to ask about the result.

| Demo | Shows |
| --- | --- |
| [`00-pitch/socket-pipe-fds`](demos/00-pitch/socket-pipe-fds) | A chat application: 30 of its 147 descriptors are sockets. |
| [`00-pitch/server-fds`](demos/00-pitch/server-fds) | One port, three `nc` clients, and four sockets in the server. |
| [`01-reminder/socket-fds`](demos/01-reminder/socket-fds) | Five sockets as descriptors 3 to 7, two buffers each, and one pair used both ways. |
| [`02-socket-types/local-vs-network`](demos/02-socket-types/local-vs-network) | A round trip: 2.9 microseconds on a Unix socket, 5.1 on a network socket to this machine. |
| [`03-socket-ops/unix`](demos/03-socket-ops/unix) | A request and a reply through one pair of Unix sockets; `accept(3) = 4`. |
| [`03-socket-ops/net-stream`](demos/03-socket-ops/net-stream) | The same with a port in place of a path. |
| [`03-socket-ops/net-dgram`](demos/03-socket-ops/net-dgram) | The same with no connection and one socket in the server. |
| [`04-socket-buffers/send-until-full`](demos/04-socket-buffers/send-until-full) | 95,232 bytes go in; the next `send()` waits for the server. |
| [`04-socket-buffers/boundaries`](demos/04-socket-buffers/boundaries) | `one`, `two`, `three` sent; `onet` received. |
| [`05-multiple-clients/echo-server`](demos/05-multiple-clients/echo-server) | 20 clients: 2.01 s one at a time, 0.10 s with a thread each, 0.50 s with a pool of four. |

## Slides

The deck delivered in the room is [`slides/network-io-live.html`](slides/network-io-live.html), rendered from [`slides/network-io-live.qmd`](slides/network-io-live.qmd).
It is deliberately thin: the diagrams, the demo results, and nothing that is better said than read.
The [full deck](../11-network-io-full/slides) carries the same structure with the detail filled in.
