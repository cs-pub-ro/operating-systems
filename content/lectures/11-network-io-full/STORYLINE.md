# Storyline: Network I/O

The planned narrative of the live delivery, one thread from start to finish.
The figure walks through it, station by station: [the storyline](media/00-pitch/storyline.svg).

![The storyline](media/00-pitch/storyline.svg)

1. **The hook:** a small server, one port, and three terminals that connect to it.
   Each terminal gets its own greeting, and all three stay connected at the same time.
   The server is one process and it created one socket.
   So how does it keep three conversations apart?
   Look at its descriptor table: there are four sockets in it, and nobody has explained the other three yet.
1. **Where we left off.**
   Last week two processes talked through a pipe.
   A pipe is one buffer in the kernel, and data goes one way through it.
   The two processes had to be relatives, because the only way to get an end of a pipe was to inherit it.
   And both were on the same machine.
   Today we remove all three limits.
1. **Four buffers.**
   A socket has a buffer for what it sends and a buffer for what it receives.
   Connect two sockets and you have four buffers and a channel that goes both ways.
   Each process holds one descriptor and both sends and receives on it.
   The descriptor is an ordinary one: `socket()` returns the lowest free entry of the table.
1. **A name for a socket.**
   A process that is not your child cannot inherit anything from you, so it has to find your socket by a name.
   For a Unix socket the name is a path in the file system.
   For a network socket it is an IP address and a port.
   The kind of name decides how far away the other process can be.
1. **Across the network.**
   The program changes one line, the address, and the same calls reach another machine.
   Inside the kernel much more changes: the bytes become packets and go through the networking stack.
   Measure it: 3 microseconds for a round trip over a Unix socket, 5 over a network socket on the same machine, and 5 milliseconds to a server in another city.
1. **Server and client.**
   The two ends do not play the same role.
   One process starts first, takes an address that everybody knows, and waits: the server.
   The others come when they need something, and they only need to know that address: the clients.
   There is one server and there are many clients.
1. **The calls.**
   The server makes four calls: `socket()`, `bind()`, `listen()`, `accept()`.
   The client makes two: `socket()`, `connect()`.
   After that the two are equal, and each sends and receives on its socket.
   We run it: `gogogo` goes one way and `GOGOGO` comes back, on the same descriptor.
1. **One socket for each client.**
   Look at what `accept()` returned: a new descriptor.
   The socket the server created only waits for clients, and never carries a byte of data.
   Every client that connects gets a socket of its own in the server.
   Three clients, four sockets: that is the table from the hook, explained.
1. **Or no connection.**
   There is a second type of socket, with no `listen()`, no `accept()` and no `connect()`.
   A datagram socket sends separate messages, each with an address on it, and the server has one socket for everybody.
   It is simpler, and it promises nothing: stop the server, and the client's send still succeeds.
1. **Full and empty.**
   `send()` copies bytes into a buffer and returns; it does not wait for the other side.
   So what happens if the other side never receives?
   We try it: the client sends 95,232 bytes and then stops, asleep inside `send()`, until the server reads.
   `recv()` sleeps in the same way on an empty buffer, and returns 0 when the other end has closed.
1. **Many clients at once.**
   A server that sleeps in `recv()` for one client cannot hear the next one.
   Twenty clients, one at a time, at 100 ms each: two seconds.
   Give every client its own thread: a tenth of a second, and as many threads as there are clients.
   Create four workers in advance and let them take connections from a queue: half a second, and never more than four threads.
1. **What should survive the week:** a socket is a descriptor with an address at each end and two buffers.
   A server waits at an address and gets a new socket for each client.
   `send()` and `recv()` wait on the buffers, so a server that serves many clients needs many flows of execution.
   Next time: whole applications built out of processes that talk this way.

## How the stations map onto the lecture

| Stations | Part |
| --- | --- |
| 1 | 00. Pitch |
| 2, 3 | 01. Reminder: pipes and sockets |
| 4, 5 | 02. Types of sockets |
| 6, 7, 8, 9 | 03. Socket operations |
| 10 | 04. Socket buffers |
| 11 | 05. Multiple clients |
| 12 | 06. Conclusion |

Station 1 is answered at station 8.
Put the `lsof` listing of the server back on the screen there, and read the four lines again with the names they now have: one listening socket and three connection sockets.

Stations 2, 3 and 10 continue lecture 10.
The ring buffer with a sleeping sender and a sleeping receiver was built there by hand and then found inside a pipe; station 10 finds it again inside a socket, twice in each direction.
Say that it is the same buffer, and the full-buffer demo needs little explanation.

Station 7 sets up station 8.
In the request-and-reply demo the line `accept(3) = 4` goes by quickly; come back to it by name at station 8, because it is the answer to the hook.

The break belongs after station 8, once the pitch has been answered.
Station 9 then opens the second half with a contrast, and stations 10 and 11 are the two longest demos.

Station 11 uses lecture 08: the queue of the pool is the producer and consumer problem, with descriptors in the buffer.
