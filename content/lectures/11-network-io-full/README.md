# Session 11: Network I/O - Full Contents

This is the complete version of the eleventh lecture: the argument in full sentences, the diagrams, the demos with their reference output, and the reading behind each part.

Read it before the lecture if you want to follow the live delivery without taking notes, and after it for everything that was said once and quickly.
The one-page plan used during the lecture is [`11-network-io-live/`](../11-network-io-live).

Lecture 10 connected two processes with a pipe: one buffer in the kernel, data in one direction, and two processes that had to be related to share it.
This lecture is about sockets, the channel that removes those three limits.
A pair of sockets carries data both ways, the two processes need not know each other, and they need not be on the same machine.
The lecture starts from a server that talks to three clients through one port, and ends with a server that serves a hundred clients at the same time.

This is the third of the lectures on I/O.
Lecture 09 was the interface and the file, lecture 10 was communication between processes on one machine, and this one is communication through sockets, on one machine and across the network.

## Learning objectives

By the end of this lecture you should be able to:

* Tell a socket from a pipe by the number of buffers, by the directions, and by how the second process finds the channel.
* Describe a socket as a file descriptor that leads to a structure in the kernel with an address at each end and two buffers.
* Tell a Unix socket from a network socket by what names it and by the path the data takes, and say when each is the right choice.
* Describe the client-server model, and list the calls each side makes to set up a connection: `socket()`, `bind()`, `listen()` and `accept()` in the server, `socket()` and `connect()` in the client.
* Explain why a server with N connected clients has N + 1 sockets, and what the listening socket is for.
* Tell a stream socket from a datagram socket by what the server needs, by what arrives and by what can be lost.
* Predict what `send()` and `recv()` do when the buffer is full, when it is empty and when the other end has closed, and explain why `recv()` can return fewer bytes than were sent in one call.
* Explain why a server needs several flows of execution to serve several clients, and compare a thread or a process for each connection with a pool of workers.

## What is here

| Part | What it answers | Demos |
| --- | --- | --- |
| [00. Pitch](#00-pitch-one-port-three-conversations) | How does one server talk to many clients through one port? | [`00-pitch/`](demos/00-pitch) |
| [01. Reminder: pipes and sockets](#01-reminder-pipes-and-sockets) | What did a pipe not do, and what is a socket made of? | [`01-reminder/`](demos/01-reminder) |
| [02. Types of sockets](#02-types-of-sockets) | What names a socket, and what does crossing the network cost? | [`02-socket-types/`](demos/02-socket-types) |
| [03. Socket operations](#03-socket-operations) | Which calls make a connection, and what does a server get for each client? | [`03-socket-ops/`](demos/03-socket-ops) |
| [04. Socket buffers](#04-socket-buffers) | What do `send()` and `recv()` do, and when do they wait? | [`04-socket-buffers/`](demos/04-socket-buffers) |
| [05. Multiple clients](#05-multiple-clients) | How does a server serve many clients at the same time? | [`05-multiple-clients/`](demos/05-multiple-clients) |
| [06. Conclusion](#06-conclusion) | What should survive the week? | none |

The slides are in [`slides/`](slides); the demos, with build instructions and reference output, are in [`demos/`](demos).
The planned narrative of the live delivery is in [`STORYLINE.md`](STORYLINE.md), with [the storyline figure](media/00-pitch/storyline.svg) that walks through it.

## 00. Pitch: One Port, Three Conversations

### A program that is mostly sockets

Lecture 10 listed the channels of a chat application with `lsof` and found that a third of them led to other processes.
The [channels demo](demos/00-pitch/socket-pipe-fds) does the same count on the main process of a chat application, this time over all its descriptors.

```text
$ lsof -p 90679 -a -d 0-9999 | awk 'NR > 1 { print $5 }' | sort | uniq -c | sort -rn
     79 REG
     27 unix
     22 a_inode
     15 FIFO
      3 netlink
      1 CHR
```

Of 147 descriptors, 79 lead to regular files.
Fifteen are ends of pipes, which were lecture 10.
Thirty are sockets: 27 Unix sockets, to other processes on the same machine, and 3 `netlink` sockets, to the kernel.

The connection to the chat servers is not in this process at all.
The application keeps it in a helper process, which has one more kind of entry.

```text
$ lsof -p 90818 -a -i
COMMAND   PID    USER  FD   TYPE  DEVICE SIZE/OFF NODE NAME
Discord 90818 student 27u  IPv4 2021645      0t0  TCP laptop:39160->server:https (ESTABLISHED)
```

That one line is a network socket: a channel whose other end is a process on another machine.
The main process reaches the helper through Unix sockets, and the helper reaches the Internet through this one.

### One server, three clients

The other side of such a connection is a server, and the [server demo](demos/00-pitch/server-fds) runs a small one.
It listens on port 4242, greets every client that connects, and keeps the connection open.

```text
$ ./server
[server] PID 456458, listening on port 4242 with descriptor 3
```

Three clients connect to it, from three other terminals, with `nc localhost 4242`.
Each gets its own greeting.

```text
$ nc localhost 4242
hello, client 2; the server holds you as descriptor 5
```

Meanwhile the server reports each arrival.

```text
[server] accept(3) = 4: client 1, from 127.0.0.1:45382
[server] accept(3) = 5: client 2, from 127.0.0.1:45390
[server] accept(3) = 6: client 3, from 127.0.0.1:45396
```

All three clients connected to the same address, port 4242 of this machine.
The server is one process, and it called `socket()` once.
Still, three conversations are open at the same time, and what one client sends does not get mixed with what another sends.

The descriptor table of the server shows how.

```text
$ lsof -p 456458 -a -d 0-1023
COMMAND    PID    USER FD   TYPE  DEVICE SIZE/OFF NODE NAME
server  456458 student 0u   CHR  136,1      0t0    4 /dev/pts/1
server  456458 student 1u   CHR  136,1      0t0    4 /dev/pts/1
server  456458 student 2u   CHR  136,1      0t0    4 /dev/pts/1
server  456458 student 3u  IPv4 2060845      0t0  TCP *:4242 (LISTEN)
server  456458 student 4u  IPv4 2060846      0t0  TCP localhost:4242->localhost:45382 (ESTABLISHED)
server  456458 student 5u  IPv4 2100340      0t0  TCP localhost:4242->localhost:45390 (ESTABLISHED)
server  456458 student 6u  IPv4 2100341      0t0  TCP localhost:4242->localhost:45396 (ESTABLISHED)
```

There are four sockets for three clients.
Descriptor 3 is marked `LISTEN` and has no client on it.
Descriptors 4, 5 and 6 are marked `ESTABLISHED`, and each names one client by its port.

![One port, three clients, four sockets](media/00-pitch/one-port.svg)

That raises the questions of the lecture.
What is a socket, and how is it different from the pipe of last week?
How does a client find a server it is not related to, possibly on another machine?
Where did descriptors 4, 5 and 6 come from, when the server created one socket?
And what does the server have to do so that the third client is answered while the first is still talking?

> **Takeaway.**
> A large application holds dozens of sockets, most of them to processes on the same machine and a few to other machines.
> A server has one socket that waits for clients and one more for each client that is connected.

## 01. Reminder: Pipes and Sockets

### What a pipe does not do

Lecture 10 ended with this definition: an inter-process channel is a buffer that the kernel keeps, with an endpoint in the descriptor table of each process, and with two operations, send and receive.
The kernel puts a receiver to sleep while the buffer is empty and a sender to sleep while it is full.

A pipe is the simplest such channel, and it has three limits.

* It has **one buffer**, so data goes one way.
  A request and a reply take two pipes.
* It has **no name**.
  The second process gets its end by inheritance, through `fork()`, so the two processes must be related.
  A FIFO adds a path, and still carries data one way.
* It lives in **one kernel**.
  Nothing a process does with a pipe reaches another machine.

A socket has none of the three limits.

![A pipe, and a pair of sockets](media/01-reminder/pipes-vs-sockets.svg)

A socket channel is a **pair of sockets**, one in each process.
Each socket has a **send buffer** and a **receive buffer**, which makes four buffers for one channel.
What one process sends goes from its send buffer to the receive buffer of the other socket, and the same happens in the opposite direction, at the same time.
Each process holds one descriptor, and both sends and receives on it.

### A socket is a descriptor

A process holds a socket the way it holds a file or a pipe: as a file descriptor, an index in its descriptor table.
`socket()` creates the socket and returns the lowest free entry, which is the rule lecture 09 gave for `open()`.

![From a descriptor to a socket](media/01-reminder/socket-structure.svg)

The entry leads to a structure in the kernel that holds three things.

* What kind of socket it is: its **family** (Unix or Internet) and its **type** (stream or datagram).
* Which channel it belongs to: its own **address** and the address of the socket at the other end.
* Its two **buffers**.

The [socket descriptors demo](demos/01-reminder/socket-fds) creates five sockets and prints what each call returns.

```text
$ ./socket-fds
1. every call that creates a socket returns a descriptor
   socket(AF_UNIX, SOCK_STREAM) = 3
   socket(AF_INET, SOCK_STREAM) = 4
   socket(AF_INET, SOCK_DGRAM)  = 5
   socketpair(AF_UNIX, SOCK_STREAM) = 6 and 7

2. every socket has two buffers
   descriptor 3: send buffer 212992 bytes, receive buffer 212992 bytes
   descriptor 4: send buffer 16384 bytes, receive buffer 131072 bytes
   descriptor 5: send buffer 212992 bytes, receive buffer 212992 bytes
   descriptor 6: send buffer 212992 bytes, receive buffer 212992 bytes
   descriptor 7: send buffer 212992 bytes, receive buffer 212992 bytes

3. the descriptor table of this process
   0 -> /dev/pts/1
   1 -> /dev/pts/1
   2 -> /dev/pts/1
   3 -> socket:[2095298]
   4 -> socket:[2095299]
   5 -> socket:[2095300]
   6 -> socket:[2095301]
   7 -> socket:[2095302]

4. one pair of sockets carries data both ways
   send(6) then recv(7) = 5: ping
   send(7) then recv(6) = 5: pong
```

The descriptors are 3, 4, 5, 6 and 7: the next free entries, in order.
In `/proc` each shows as `socket:[N]`, where a pipe showed as `pipe:[N]`.
Every socket reports two buffer sizes, even the three that are not connected to anything yet.

The last part uses `socketpair()`, which returns two sockets that are already connected to each other.
A message goes from 6 to 7, and another from 7 to 6, over the same pair.
With `pipe()` the second message would have needed a second pipe.

Because a socket is a descriptor, everything lecture 09 and lecture 10 said about descriptors holds for it.
`read()` and `write()` work on a socket.
`fork()` copies it, `dup2()` moves it, `close()` releases it, and the socket itself goes away when its last descriptor is closed.
`send()` and `recv()` are `write()` and `read()` with one more argument, for options, and they work only on sockets.

### Finding the other end

A pipe had no name, and that tied it to one family of processes.
Lecture 10 put the four channels side by side by how the second process attaches.

| Channel | The other process attaches | Identified by | Who can attach |
| --- | --- | --- | --- |
| pipe | by being created with the descriptors | nothing: it is inherited | a child, or a sibling |
| FIFO | with `open()` | a path | any process on the machine |
| Unix socket | with `connect()` | a path | any process on the machine |
| network socket | with `connect()` | IP addresses and ports | any process, on any machine |

A socket is found by an **address**.
One process gives its socket an address and waits there; the other creates a socket of its own and connects it to that address.
The process that waits is called the **server**, and the one that connects is the **client**.
The rest of the lecture is about the two kinds of address, the calls on each side, and what the server does when more than one client connects.

> **Takeaway.**
> A socket is a file descriptor that leads to an address at each end and to two buffers.
> A pair of sockets carries data both ways between two processes that only need to agree on an address.

## 02. Types of Sockets

### Unix sockets

A **Unix socket**, also called a local or Unix domain socket, connects two processes on the same machine.
Its address is a **path** in the file system.

```c
struct sockaddr_un address;

address.sun_family = AF_UNIX;
strcpy(address.sun_path, "/run/app.sock");
```

The server binds its socket to the path, and an entry appears in the directory.
`ls -l` marks it with an `s`, where a FIFO had a `p`, and its size is 0.

```text
$ ls -l socket_channel
srwxrwxr-x 1 student student 0 Dec 13 17:51 socket_channel
```

The entry holds no data.
It is the place where a client finds the server, and the usual file permissions decide who may connect.
The data itself never touches the file system: the kernel copies it from the send buffer of one socket to the receive buffer of the other, in memory.

Unix sockets are how the parts of one system talk to each other.
A graphical program talks to the display server through one, the `docker` command talks to the Docker daemon through `/run/docker.sock`, and a web application on the same host as its database usually reaches it through one.
The 27 `unix` entries of the chat application in the pitch are of this kind.

### Network sockets

A **network socket**, also called an Internet or Berkeley socket, connects two processes that can be on different machines.
Its address has two parts.

* An **IP address** names a machine on the network, such as `10.0.0.7`.
* A **port**, a number from 1 to 65535, names one socket on that machine.

```c
struct sockaddr_in address;

address.sin_family = AF_INET;
address.sin_port = htons(4242);
inet_pton(AF_INET, "10.0.0.7", &address.sin_addr);
```

`htons()` writes the port in the byte order that the network uses, which is big-endian on every machine.

A connection between two network sockets is identified by four values: the IP address and the port of one end, and the IP address and the port of the other.
This answers part of the pitch.
The three connections to the server all have `127.0.0.1:4242` at the server end, and they differ at the client end, in the ports 45382, 45390 and 45396.
The kernel reads the four values in every packet that arrives and knows which socket it is for.

The address `127.0.0.1`, with the name `localhost`, is the **loopback** address.
It means "this machine", and what is sent to it never reaches a network card.
A client and a server on the same machine can talk through network sockets by using it, which is what every demo in this lecture does.

### The same calls, a longer road

![Local sockets and network sockets](media/02-socket-types/local-vs-network.svg)

For the program, the two kinds of socket differ in one line: the address it fills in.
For the kernel they differ a great deal.
Data sent on a Unix socket is copied into the buffer of the other socket.
Data sent on a network socket goes through the **networking stack**: it is cut into packets, each packet gets the addresses and a checksum, and the packets go to a network card, across the network and up the stack of the other machine.
On the loopback address the packets skip the card and the wire, and still go through the stack.

The [local and network demo](demos/02-socket-types/local-vs-network) measures the difference.
A parent and its child send one byte back and forth 200,000 times, over a Unix socket and then over a network socket to `127.0.0.1`.

```text
$ ./ping-pong unix
unix socket: 200000 round trips in 0.57 s, 2.9 microseconds each
$ ./ping-pong tcp
tcp  socket: 200000 round trips in 1.01 s, 5.1 microseconds each
```

The two processes are on the same machine both times, and the same program runs both times.
The round trip through the networking stack takes almost twice as long as the one through a Unix socket.

A real network adds the time the packets travel.

```text
$ ping -c 3 1.1.1.1
rtt min/avg/max/mdev = 4.091/4.668/5.339/0.513 ms
```

A round trip to a server on the Internet took about 5 milliseconds from the machine these numbers were taken on, a thousand times longer than the round trip on the same machine.
The speed of a network socket depends on the network card, on the distance and on how busy the network is, and the program has no control over any of the three.

| | Unix socket | Network socket |
| --- | --- | --- |
| family | `AF_UNIX` | `AF_INET`, or `AF_INET6` for IPv6 |
| address | a path | an IP address and a port |
| reaches | processes on the same machine | processes on any machine |
| who may connect | decided by the permissions of the path | anybody who can reach the address |
| the data travels | by a copy in memory | through the networking stack |
| a round trip here | 2.9 microseconds | 5.1 microseconds on loopback, about 5 ms to the Internet |

Use a Unix socket when both processes are on the same machine: it is faster, and the file permissions protect it.
Use a network socket when the other process may be elsewhere.

> **Takeaway.**
> A Unix socket is named by a path and connects processes on one machine through a copy in memory.
> A network socket is named by an IP address and a port and connects processes anywhere, through the networking stack.
> The program changes one address to move from one to the other.

## 03. Socket Operations

### Server and client

The two processes of a socket channel do not have the same role.

![The client-server model](media/03-socket-ops/client-server.svg)

The **server** starts first.
It gives a socket an address that clients know in advance, and waits.
The **clients** start whenever they need something.
A client knows the address of the server, connects to it, sends a request and waits for the reply.
There is one server and there can be many clients, and they come and go while the server stays.

This is the model behind most of what a computer does over a network.
A web server waits on port 443 and browsers are its clients; an SSH server waits on port 22; a database waits on a port or on a Unix socket, and the applications that use it are its clients.

### The calls of a connection

![The calls of a connection](media/03-socket-ops/sequence.svg)

The server makes four calls before any client can reach it.

1. `socket()` creates a socket and returns its descriptor.
1. `bind()` gives the socket an address: a path, or an IP address and a port.
1. `listen()` turns it into a **listening socket**, one that accepts connections and never carries data.
1. `accept()` waits until a client connects, and returns a **new socket**, connected to that client.

The client makes two.

1. `socket()` creates a socket.
1. `connect()` connects it to the address of the server.

The client does not call `bind()`.
Nobody needs to find the client, so the kernel picks a free port for its end.

After `accept()` and `connect()` have returned, the roles no longer differ.
Each side has one socket, and each can `send()` and `recv()` on it.
When one side calls `close()`, the other side's next `recv()` returns 0, as a `read()` did on a pipe whose write end was closed.

### A request and a reply, through a Unix socket

Lecture 10 passed a request and a reply between two processes through two pipes, and then through two FIFOs.
The [Unix socket demo](demos/03-socket-ops/unix) does the same exchange through one pair of sockets.
The client sends `gogogo`, and the server sends it back in capitals.

The server runs in the first terminal and stops at `accept()`.

```text
$ ./server
[server] socket(AF_UNIX, SOCK_STREAM) = 3
[server] bind(3, "socket_channel") done
[server] listen(3) done
[server] accept(3) ...
```

The client runs in the second terminal.

```text
$ ./client
[client] socket(AF_UNIX, SOCK_STREAM) = 3
[client] connect(3, "socket_channel") done
[client] send(3) = 7: gogogo
[client] recv(3) = 7: GOGOGO
```

The first terminal goes on.

```text
[server] accept(3) = 4
[server] recv(4) = 7: gogogo
[server] send(4) = 7: GOGOGO
[server] accept(3) ...
```

Three things in this output are worth a second look.

The client sends and receives on the same descriptor, 3.
With FIFOs it needed two, one for each direction.

The server never sends or receives on descriptor 3.
`accept(3)` returned 4, and the exchange with the client happens on 4.
Descriptor 3 is used again only for the next `accept()`.

A client that runs when no server is there is told so at once.

```text
$ ./client
[client] socket(AF_UNIX, SOCK_STREAM) = 3
(client.c, 37): connect: Connection refused
```

`connect()` fails with *connection refused* when the path exists and no socket is listening on it, and with *no such file or directory* when the path is gone.
A FIFO would have made the client wait in `open()`.

### The same, with a port

The [stream network socket demo](demos/03-socket-ops/net-stream) is the same pair of programs with network sockets.
The calls are the same six, and the address is `0.0.0.0:4242` in place of a path.

```text
$ ./server
[server] socket(AF_INET, SOCK_STREAM) = 3
[server] bind(3, 0.0.0.0:4242) done
[server] listen(3) done
[server] accept(3) ...
[server] accept(3) = 4: a client at 127.0.0.1:41970
[server] recv(4) = 7: gogogo
[server] send(4) = 7: GOGOGO
[server] accept(3) ...
[server] accept(3) = 4: a client at 127.0.0.1:41982
[server] recv(4) = 7: gogogo
[server] send(4) = 7: GOGOGO
```

```text
$ ./client
[client] socket(AF_INET, SOCK_STREAM) = 3
[client] connect(3, 127.0.0.1:4242) done, from 127.0.0.1:41970
[client] send(3) = 7: gogogo
[client] recv(3) = 7: GOGOGO
```

The server binds to `0.0.0.0`, which means every address this machine has, so clients on other machines can reach it too.
`./client 10.0.0.7` connects to a server on the machine with that address, with no other change.

The client ran twice, and its end of the connection had port 41970 the first time and 41982 the second.
The kernel chose both.
The server learned them from `accept()`, which fills in the address of the client.

A stream network socket uses the protocol **TCP**.
TCP is what makes the stream reliable over a network that loses and reorders packets: it numbers the bytes, sends again what was lost and puts everything back in order before `recv()` sees it.
How it does that belongs to a networking course; for this lecture, TCP is the name `lsof` and `ss` print for a stream network socket.

### One socket for each client

The server of the pitch can now be explained.

It created one socket, bound it to port 4242 and called `listen()`.
That is descriptor 3, the listening socket.
Each `accept(3)` returned a new socket for the client that had just connected: 4, 5 and 6.
The server of the pitch never closes them, which is why `lsof` showed all three; the servers in this part close each one before the next `accept()`, which is why they get 4 again every time.

A server that has N clients connected holds **N + 1 sockets**: one listening socket and N connection sockets.
The listening socket has only a local address, `*:4242`.
Each connection socket has both ends filled in, and that is how the kernel tells them apart.

`ss` shows the same from the point of view of the kernel.

```text
$ ss -tn 'sport = :4242'
State Recv-Q Send-Q Local Address:Port  Peer Address:Port
ESTAB 0      0          127.0.0.1:4242     127.0.0.1:45382
ESTAB 0      0          127.0.0.1:4242     127.0.0.1:45396
ESTAB 0      0          127.0.0.1:4242     127.0.0.1:45390
$ ss -ltn 'sport = :4242'
State  Recv-Q Send-Q Local Address:Port Peer Address:Port
LISTEN 0      16           0.0.0.0:4242      0.0.0.0:*
```

### Datagrams: no connection

Everything so far used `SOCK_STREAM`: a connection is set up, and then bytes flow in order.
The other type is `SOCK_DGRAM`, the **datagram socket**, and for network sockets its protocol is **UDP**.

A datagram socket sends separate messages, called datagrams.
There is no connection, so there is no `listen()`, no `accept()` and no `connect()`.
Each message carries the address it is for, and arrives with the address it came from.

![A connection for each client, or one socket for all](media/03-socket-ops/stream-vs-datagram.svg)

The [datagram socket demo](demos/03-socket-ops/net-dgram) repeats the request and the reply once more.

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
```

```text
$ ./client
[client] socket(AF_INET, SOCK_DGRAM) = 3
[client] sendto(3, 127.0.0.1:4242) = 7: gogogo
[client] recvfrom(3) = 7: GOGOGO
```

The server made two calls, `socket()` and `bind()`, and has one socket.
Two clients sent a request each, and both requests arrived on descriptor 3.
The server tells them apart by the address `recvfrom()` returns, and uses that address in `sendto()` for the reply.
A datagram server with N clients has **one socket**.

The price is that nothing is promised.
With the server stopped, the client still succeeds in sending.

```text
$ ./client
[client] socket(AF_INET, SOCK_DGRAM) = 3
[client] sendto(3, 127.0.0.1:4242) = 7: gogogo
[client] recvfrom(3) = -1: Resource temporarily unavailable
```

`sendto()` returned 7: the message left, and nobody was there to receive it.
The client then waited for a reply and gave up after the two seconds it had set as a limit.
A stream client learned at `connect()` that there was no server; a datagram client learns nothing unless it waits and counts.
On a real network a datagram can also be lost on the way, or arrive after one that was sent later.

| | Stream socket | Datagram socket |
| --- | --- | --- |
| type, and protocol on the network | `SOCK_STREAM`, TCP | `SOCK_DGRAM`, UDP |
| calls in the server | `socket()`, `bind()`, `listen()`, `accept()` | `socket()`, `bind()` |
| calls in the client | `socket()`, `connect()` | `socket()` |
| sockets in a server with N clients | N + 1 | 1 |
| what arrives | bytes, in order, none lost | whole messages; some may be lost or out of order |
| no server at the address | `connect()` fails | nothing says so |
| used by | the web, SSH, mail, databases | DNS, video calls, games |

A program uses a stream socket when every byte must arrive, and a datagram socket when a late message is worth less than no message, as in a video call, or when one small request and one small reply do not justify setting up a connection, as in DNS.

> **Takeaway.**
> A server binds a socket to an address and listens; a client connects to that address.
> For a stream socket, `accept()` returns a new socket for each client, so a server with N clients has N + 1 sockets.
> A datagram server has one socket for all its clients, and no promise that a message arrives.

## 04. Socket Buffers

### What `send()` and `recv()` do

![What send() and recv() do](media/04-socket-buffers/send-recv.svg)

`send()` copies bytes from the memory of the process into the send buffer of the socket, and returns.
It does not wait for the other process to receive them, and when it returns the bytes may still be in the buffer.
The kernel moves them to the receive buffer of the other socket, directly for a Unix socket and through the networking stack for a network socket.
`recv()` copies bytes from the receive buffer into the memory of the process.

Each call is a copy between user space and a buffer in the kernel, with a wait added when the buffer cannot serve it.

* `send()` finds room in the buffer: it copies and returns the number of bytes it copied.
* `send()` finds the buffer full: the caller sleeps until there is room.
* `recv()` finds bytes in the buffer: it copies them out and returns how many.
* `recv()` finds the buffer empty: the caller sleeps until bytes arrive.

A sleeping caller is in the blocked state of lecture 07.
It uses no processor time, and the kernel wakes it when the other end makes room or sends data.
This is the ring buffer of lecture 10, with its sleeping sender and its sleeping receiver, twice in each direction.

Lecture 09 met calls that wait, too: a `read()` from a file waits for the disk.
That wait is short and always ends.
A `recv()` waits for another process, and it lasts as long as that process takes; if the other process never sends, the wait never ends.

### A sender that nobody listens to

The [full buffers demo](demos/04-socket-buffers/send-until-full) shows the second case.
The server accepts a connection on a Unix socket and does not call `recv()` until ENTER is pressed.
The client sends 1 MiB, 1,024 bytes at a time, and prints a running total.

```text
$ ./server
[server] waiting for a client on "full.socket"
[server] accept(3) = 4; not receiving anything yet
[server] press ENTER to start receiving ...
```

```text
$ ./client
[client] PID 456575, connected; sending 1048576 bytes, 1024 at a time
[client] 95232 bytes sent
```

The total stops at 95,232 bytes.
The client has not ended and has not failed, and a third terminal shows what it is doing.

```text
$ ps -o pid,stat,wchan:22,cmd -p 456575
    PID STAT WCHAN                  CMD
 456575 S    sock_wait_for_wmem     ./client
```

It is asleep (`S`) inside the kernel, in a function whose name says what it waits for: memory to write into.
The 94th `send()` has not returned.

![A sender that nobody listens to](media/04-socket-buffers/full-buffers.svg)

When ENTER is pressed in the first terminal, the server starts to receive, room appears, and the client finishes.

```text
[client] 1048576 bytes sent
[client] done; the longest send() took 2.70 s
```

```text
[server] recv(4) = 0: the client closed the connection
[server] 1048576 bytes received, in 551 calls
```

One `send()` took 2.70 seconds, which is the time the server was left waiting for ENTER.
All the others returned at once.

Nobody wrote this waiting into either program.
The buffers have a size, and the kernel slows a sender down to the speed of its receiver, exactly as a full pipe stopped `yes` in lecture 10.
The limit that stopped the client is the size of its send buffer, 212,992 bytes; the kernel counts its own bookkeeping for every message against that limit, which is why 95,232 bytes of data filled it.

The same demo shows a danger.
A server that stops reading from one client, because it is busy or because of a bug, stops that client inside `send()` with no error and no message.
Two programs that each send a large amount before receiving can stop each other for good, which is the deadlock of lecture 08 made of two full buffers.

### What the calls return

Neither call promises to move as many bytes as it was asked to.
The [boundaries demo](demos/04-socket-buffers/boundaries) sends three messages with three calls, through a stream socket and then through a datagram socket, and receives them.

```text
$ ./boundaries
1. a stream socket (SOCK_STREAM)
   send("one") = 3
   send("two") = 3
   send("three") = 5
   recv(up to 4 bytes) = 4: "onet"
   recv(up to 32 bytes) = 7: "wothree"
   recv(up to 32 bytes) = 0: ""

2. a datagram socket (SOCK_DGRAM)
   send("one") = 3
   send("two") = 3
   send("three") = 5
   recv(up to 32 bytes) = 3: "one"
   recv(up to 32 bytes) = 3: "two"
   recv(up to 4 bytes) = 4: "thre"
```

On the **stream socket** the three messages became eleven bytes in a buffer.
The first `recv()` asked for 4 and got `onet`: the end of one message and the start of the next.
The second asked for 32 and got the 7 that were left.
A stream socket keeps the order of the bytes and does not keep the borders between one `send()` and the next.
A program that sends messages over a stream has to mark where each one ends, with a length in front of it or with a character such as a newline, and has to call `recv()` in a loop until it has a whole message.

The third `recv()` returned 0, after the sending side was closed.
A return of 0 means that the other end has closed and nothing more will come, and it is the only way a receiver learns that.

On the **datagram socket** each `recv()` returned one message, as it was sent.
The third asked for 4 bytes of a message of 5, got `thre`, and the last byte was thrown away.
A datagram arrives whole or not at all, and a receiver whose buffer is too small loses the rest.

| | `send()` | `recv()` |
| --- | --- | --- |
| returns a positive number | bytes copied into the buffer; can be fewer than asked | bytes copied out; whatever was there, up to what was asked |
| waits | when the send buffer is full | when the receive buffer is empty |
| the other end has closed | fails with `EPIPE`, and the process gets `SIGPIPE` | returns 0, once the buffer is empty |
| returns -1 | on an error; `errno` says which | on an error; `errno` says which |

> **Takeaway.**
> `send()` and `recv()` copy bytes between the process and a buffer of the socket, and put the caller to sleep when the buffer is full or empty.
> On a stream socket they move bytes, with no borders between messages, and a `recv()` that returns 0 means the other end has closed.

## 05. Multiple Clients

### One at a time

The servers of part 03 have a loop with three steps: accept a connection, serve the client, go back to `accept()`.

```c
while (1) {
	fd = accept(listen_fd, NULL, NULL);
	handle_connection(fd);
}
```

While `handle_connection()` runs, nobody calls `accept()`.
If the client is slow, or just stays connected and says nothing, the server sits in `recv()` on that client's socket and every other client waits.

The [echo server demo](demos/05-multiple-clients/echo-server) is a server that sends back whatever it receives, and takes 100 ms to "process" each message.
Started as `./server serial`, it is the loop above.
With two `nc` clients connected, the second one types a line and gets nothing back until the first one leaves.

The second client was not refused.
Its `connect()` returned at once, because the kernel completes connections on behalf of a listening socket and keeps them in a queue until the server calls `accept()`.
The second argument of `listen()` is the length of that queue.
The client is connected, its message is in the receive buffer of a socket that the server has not picked up yet, and it waits.

`./clients` starts 20 clients at the same time, each of which sends one message and waits for it to come back.

```text
$ ./clients
20 clients, one message each: all answered after 2.01 s
the client that waited longest waited 2.00 s
```

Twenty requests of 100 ms, one after the other, take two seconds, and the last client waits for all the others.

### A flow of execution for each client

A thread that sleeps in `recv()` can do nothing else.
To serve two clients at the same time, the server needs two flows of execution, so that one can wait for the first client while the other works for the second.

![Three ways to serve many clients](media/05-multiple-clients/serving.svg)

The direct way is to create one for every connection.
The main thread only calls `accept()`, and hands each new socket to a new thread or a new process.

```c
while (1) {
	fd = accept(listen_fd, NULL, NULL);
	pthread_create(&thread, NULL, connection_thread, (void *)(intptr_t)fd);
}
```

```text
$ ./server threads
[server] PID 456985, mode "threads", listening on port 4242
[thread 1] serving descriptor 4
[thread 2] serving descriptor 5
[thread 3] serving descriptor 6
[thread 4] serving descriptor 7
```

```text
$ ./clients
20 clients, one message each: all answered after 0.10 s
the client that waited longest waited 0.10 s
```

All twenty clients are answered in the time of one request.

`./server processes` does the same with `fork()` in place of `pthread_create()`, and the times are the same.
The child inherits the connection socket through its copy of the descriptor table, which is lecture 10's inheritance used on a socket, and the parent closes its own copy and goes back to `accept()`.
The difference between the two is the one from lecture 06.
Threads share the memory of the server, so they can share a cache or a counter and they need locks to do it; a crash in one takes all of them down.
Processes are isolated from each other, and cost more to create.

Both have the same weakness: the number of threads or processes is decided by the clients.
A thousand clients are a thousand threads, each with its stack, and creating and ending one for every connection is work that serves nobody.
This is the question Dan Kegel put in 1999 under the name of the [C10k problem](https://www.kegel.com/c10k.html): how does one server handle ten thousand clients at the same time?

### A pool of workers

The usual answer is to decide the number in advance.
The server creates a fixed number of threads when it starts, the **workers**, and a **queue**.
The main thread accepts connections and puts each socket in the queue; each worker takes a socket from the queue, serves that client and comes back for the next.

```c
/* The main thread. */
while (1) {
	fd = accept(listen_fd, NULL, NULL);
	queue_put(fd);
}

/* Each worker. */
while (1)
	handle_connection(queue_get());
```

The queue is the ring buffer of lecture 10 with descriptors in it instead of bytes, protected by the mutex and the two condition variables of lab 08.
A worker with nothing to do sleeps in `queue_get()`.

```text
$ ./server pool
[server] PID 457230, mode "pool", listening on port 4242
[server] 4 workers wait for connections
[worker 1] serving descriptor 4
[worker 4] serving descriptor 7
[worker 3] serving descriptor 5
[worker 2] serving descriptor 6
[worker 1] descriptor 4: the client is gone
[worker 3] descriptor 5: the client is gone
[worker 1] serving descriptor 8
```

```text
$ ./clients
20 clients, one message each: all answered after 0.50 s
the client that waited longest waited 0.50 s
```

Four workers serve four clients at a time, so twenty clients take five rounds of 100 ms.

| `./server` | 20 clients | 100 clients | Flows of execution |
| --- | ---: | ---: | --- |
| `serial` | 2.01 s | 10.03 s | 1 |
| `processes` | 0.10 s | 0.12 s | one process for each connection |
| `threads` | 0.10 s | 0.12 s | one thread for each connection |
| `pool` | 0.50 s | 2.51 s | 4 threads, always |

The pool is slower than a thread for each connection in this test, and that is its purpose: it has a limit.
Under any load it has four threads, the clients that do not fit wait in the queue, and the server keeps working.
A real server sets the size of the pool from the number of processors and from how long its requests wait, and some grow and shrink the pool between two limits as the load changes.
A pool can be made of processes as well, created with `fork()` before the first client arrives, which is called pre-forking.

### Past one thread for each client

A pool still spends one thread on every client that is being served, even while that client is silent.
A server with ten thousand open connections, most of them idle, cannot afford that.

The answer there is to stop sleeping in `recv()` on one socket.
The server asks the kernel which of its sockets have data, with `poll()` or `epoll`, and one thread serves all of those in turn; this is called asynchronous or event-driven I/O, and it is often combined with a pool.
It is how `nginx` and most servers that hold very many connections are built, and it is outside this lecture.

> **Takeaway.**
> A flow of execution that waits in `recv()` serves one client.
> A server that serves many clients at once has many flows of execution: one for each connection, or a pool of a fixed size that takes connections from a queue.

## 06. Conclusion

The server of the pitch had one port, three clients and four sockets, and each part of the lecture explained a piece of it.

* A **socket** is a file descriptor that leads to a structure in the kernel with an address at each end and **two buffers**, one for sending and one for receiving.
* A pair of sockets carries data **both ways** between two processes, which need not be related and need not be on the same machine.
* A **Unix socket** is named by a path and stays on one machine; a **network socket** is named by an IP address and a port and goes through the networking stack.
* One process is the **server**: it calls `socket()`, `bind()`, `listen()` and `accept()`, and waits.
  The others are **clients**: they call `socket()` and `connect()`.
* For a **stream** socket `accept()` returns a new socket for each client, so a server with N clients has **N + 1 sockets**; a **datagram** server has one socket and no connections.
* `send()` and `recv()` copy bytes to and from the buffers.
  `send()` **waits** when the send buffer is full, `recv()` waits when the receive buffer is empty, and `recv()` returns 0 when the other end has closed.
* A stream has **no message borders**: a `recv()` returns what is in the buffer, which can be part of a message or several.
* To serve several clients at the same time a server needs **several flows of execution**: a thread or a process for each connection, or a pool of workers.

If one thing survives the week, make it this.

> **Takeaway.**
> A socket is a descriptor with an address at each end and two buffers.
> A server waits at an address and gets a new socket for each client; `send()` and `recv()` wait on the buffers, so serving many clients takes many flows of execution.

## Where this goes next

* **Lab 11**, sockets, is the practical side of this lecture.
  Start at [`labs/11-sockets-full/`](../../labs/11-sockets-full).
* **Lecture 12** is about inter-application interaction, and the applications it looks at talk through the sockets of this lecture.
* **Lecture 10**, behind: the inter-process channel, the ring buffer, the sleeping sender and the sleeping receiver, `SIGPIPE`, and the table of how a second process finds a channel.
* **Lecture 09**, behind: the descriptor, the descriptor table and the lowest-free-entry rule, which `socket()` and `accept()` follow.
* **Lecture 08 and lab 08**, behind: the queue of the worker pool is the producer and consumer problem, and two full buffers are a deadlock.
* **Lecture 07**, behind: a thread that waits in `recv()`, `send()` or `accept()` is blocked, and a pool of workers is a small scheduler.
* **Lecture 06**, behind: a thread or a process for each connection is the choice between sharing memory and being isolated.
* **A networking course**, ahead: what TCP, UDP and IP do between the two network cards, how addresses are assigned, and how a name such as `example.com` becomes an IP address.

## References

### Manuals

* `man 2 socket`, `man 2 bind`, `man 2 listen`, `man 2 accept`, `man 2 connect`
* `man 2 send`, `man 2 recv`, for `sendto()`, `recvfrom()` and the flags
* `man 7 socket`, for `SO_SNDBUF`, `SO_RCVBUF`, `SO_REUSEADDR` and `SO_RCVTIMEO`
* `man 7 unix`, `man 2 socketpair`
* `man 7 ip`, `man 7 tcp`, `man 7 udp`
* `man 3 getaddrinfo`, for turning a name into an address
* `man 2 poll`, `man 7 epoll`, for part 05's last section

### Tools

* `lsof -p <PID> -a -i`: the network sockets of a process; `lsof -U` lists Unix sockets
* `ss -tn`, `ss -ltn`, `ss -xn`: connected, listening and Unix sockets, from the kernel's side; `-p` adds the process, `-m` the memory of the buffers
* `nc <host> <port>` and `nc -l -p <port>`: a client and a server from the command line, for trying a program against
* `ls -l /proc/<PID>/fd`: the descriptor table; a socket shows as `socket:[N]`
* `strace -e trace=network <program>`: the socket calls a program makes
* `ping <host>`: the round trip time to another machine

### Kernel documentation

* [`net/unix/af_unix.c`](https://elixir.bootlin.com/linux/latest/source/net/unix/af_unix.c), Unix sockets
* [`net/socket.c`](https://elixir.bootlin.com/linux/latest/source/net/socket.c), where the socket system calls enter the kernel
* [IP sysctl](https://docs.kernel.org/networking/ip-sysctl.html), for `tcp_rmem`, `tcp_wmem` and the other limits under `/proc/sys/net`

### Books

* Kerrisk, *The Linux Programming Interface*, chapters 56 (sockets: introduction), 57 (Unix domain), 59 (Internet domains), 60 (server design) and 61 (advanced topics)
* Stevens, Fenner and Rudoff, *UNIX Network Programming, Volume 1*, chapters 4 (elementary TCP sockets), 8 (elementary UDP sockets) and 30 (client and server design alternatives)
* Stevens and Rago, *Advanced Programming in the UNIX Environment*, chapters 16 (network IPC: sockets) and 17 (advanced IPC)
* Arpaci-Dusseau, [*Operating Systems: Three Easy Pieces*](https://pages.cs.wisc.edu/~remzi/OSTEP/), chapter 33 (event-based concurrency)
* Tanenbaum and Bos, *Modern Operating Systems*, chapter 10, the part on networking in Linux

### Worth reading

* Beej's [Guide to Network Programming](https://beej.us/guide/bgnet/), the usual first reading on sockets in C
* Dan Kegel, [The C10K problem](https://www.kegel.com/c10k.html)
* [Berkeley sockets](https://en.wikipedia.org/wiki/Berkeley_sockets) and [Unix domain socket](https://en.wikipedia.org/wiki/Unix_domain_socket), on Wikipedia
