# Demo: One Port, Many Connections

A server that accepts connections on port 4242, greets each client and keeps the connection open.

## Goal

See that a server gets a new file descriptor for every client that connects, and that one of its sockets has no client at all.

## Background

The server creates one socket, binds it to port 4242 and listens on it.
It then calls `accept()` in a loop.
Each `accept()` waits for a client and returns a descriptor; the server sends a greeting on it and does not close it.

The client is `nc` (netcat): `nc localhost 4242` connects to port 4242 on this machine, prints what the server sends and sends what is typed.

## Build and run

Four terminals: one for the server and three for the clients.

```console
make
./server                              # first terminal
nc localhost 4242                     # second, third and fourth terminal
lsof -p <PID of server> -a -d 0-1023  # any terminal, between two clients
ss -tn 'sport = :4242'
```

Stop the clients and the server with `Ctrl+C`.

## Results and explanations

```text
$ ./server
[server] PID 456458, listening on port 4242 with descriptor 3
[server] accept(3) = 4: client 1, from 127.0.0.1:45382
[server] accept(3) = 5: client 2, from 127.0.0.1:45390
[server] accept(3) = 6: client 3, from 127.0.0.1:45396
```

```text
$ nc localhost 4242
hello, client 2; the server holds you as descriptor 5
```

Before any client connects, the server has four descriptors: the terminal three times, and the socket.

```text
$ ls -l /proc/456458/fd
lrwx------ 1 student student 64 Dec 13 17:50 0 -> /dev/pts/1
lrwx------ 1 student student 64 Dec 13 17:50 1 -> /dev/pts/1
lrwx------ 1 student student 64 Dec 13 17:50 2 -> /dev/pts/1
lrwx------ 1 student student 64 Dec 13 17:50 3 -> socket:[2060845]
```

With three clients connected it has seven.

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

**Descriptor 3 is the listening socket.**
It has an address at one end only, `*:4242`, and its state is `LISTEN`.
No data goes through it; the server uses it for `accept()`.

**Descriptors 4, 5 and 6 are connection sockets**, one for each client.
Each was returned by an `accept()`, and each has both ends filled in.
The three have the same address at the server's end, port 4242, and differ in the port of the client.

**Each client has one socket**, on its descriptor 3, with the same pair of addresses the other way around.

```text
$ lsof -c nc -a -i
COMMAND    PID    USER FD   TYPE  DEVICE SIZE/OFF NODE NAME
nc      456465 student 3u  IPv4 2092527      0t0  TCP localhost:45382->localhost:4242 (ESTABLISHED)
nc      456469 student 3u  IPv4 2091659      0t0  TCP localhost:45390->localhost:4242 (ESTABLISHED)
nc      456473 student 3u  IPv4 2102670      0t0  TCP localhost:45396->localhost:4242 (ESTABLISHED)
```

A server with N clients connected has N + 1 sockets.
Part 03 of the lecture explains the calls that produce them.

## Going further

* Stop the second client with `Ctrl+C` and run `lsof` on the server again.
  Descriptor 5 is still there.
  What would the server have to do to notice that the client left, and to give the descriptor back?
* Connect a fourth client after that.
  Which descriptor does it get, and why not 5?
* Type a line in one of the clients.
  The server does not read it; where is it?
  `ss -tn 'sport = :4242'` has a `Recv-Q` column.
* The server calls `listen(listen_fd, 16)`.
  Find the 16 in the output of `ss -ltn 'sport = :4242'`.
* Start a second `./server` while the first is running.
  Which call fails, and with what error?

## References

* `man 2 accept`, `man 2 listen`
* `man 1 nc`
* `man 8 ss`, under *State filter* and the expression syntax
