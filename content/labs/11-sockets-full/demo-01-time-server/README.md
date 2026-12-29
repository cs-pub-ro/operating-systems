# Demo 01: A Server That Tells the Time

**Tools:** GCC, Make, nc, ss

**Directory**: `demo-01-time-server/`

## Goal

Reference implementation of a TCP server that sends each client the time, then prints what the client sends, until the client closes the connection.
It is the smallest server with all four calls, `socket()`, `bind()`, `listen()` and `accept()`, and it serves one client at a time.

## Background

```c
int socket(int domain, int type, int protocol);
int bind(int fd, const struct sockaddr *addr, socklen_t len);
int listen(int fd, int backlog);
int accept(int fd, struct sockaddr *addr, socklen_t *len);
```

* `socket()` creates a socket that has no address yet.
  `AF_INET` and `SOCK_STREAM` make it TCP over IPv4.
* `bind()` gives it an address and a port, in a `struct sockaddr_in`.
* `listen()` makes it a listening socket.
  From then on, the kernel completes the connections to the port by itself, and queues them.
* `accept()` takes the first connection from the queue, and returns a new socket for it.
  The listening socket goes on listening.

The functions take a `struct sockaddr *`, because the same calls work for other families: IPv6, and the UNIX sockets of bonus 02.
Lecture 11, part 03, *Socket Operations*, has the same calls, in its echo server.

Files:

* `time_server.c` - the solution.
* `test.sh` - the line with the time, the client's bytes on the standard output, one client at a time, and a restart on the same port.

## Build & Run

```console
make
./time_server
```

```text
[server] listening on port 5000
```

In a second terminal:

```console
nc localhost 5000
```

```text
2026-12-28 22:38:04
```

The server prints `[server] connection from 127.0.0.1:59734, socket 4` on its standard error, then each line typed in `nc` on its standard output.

## Results and Explanations

### TODO 1: the socket

```C
listen_fd = socket(AF_INET, SOCK_STREAM, 0);
```

The 0 picks the protocol of the family and the type, which is TCP.
The result is a descriptor, the same kind of number as for a file or a pipe.

### TODO 2: `SO_REUSEADDR`

```C
if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR,
	       &on, sizeof(on)) < 0) {
```

The side of a TCP connection that closes first keeps it in the state `TIME-WAIT` for a minute, so that late packets of the old connection are not taken for a new one.
When the server is stopped while a client is connected, the server's side is that one, and the port is still in use.
Without the option, a restart fails:

```text
bind: Address already in use
```

`ss -tan` shows the connection in `TIME-WAIT`.
With the option, `bind()` accepts the port, and the restart works at once.

### TODO 3: the address, in network byte order

```C
memset(&addr, 0, sizeof(addr));
addr.sin_family = AF_INET;
addr.sin_addr.s_addr = htonl(INADDR_ANY);
addr.sin_port = htons(port);
```

`INADDR_ANY`, 0.0.0.0, means every address of the machine: the server accepts connections that come to `127.0.0.1` and to its network addresses.
The address and the port are stored most significant byte first, the order of the network, and an x86 processor stores numbers the other way round.
`htons()` and `htonl()` (*host to network, short* and *long*) swap the bytes on such a processor, and do nothing on one that already uses the network's order.

Without `htons()`, the port 5000, 0x1388, is stored as 0x8813, and `ss -tln` shows the server on port 34835.
`htonl(INADDR_ANY)` changes nothing, because 0 is the same in any order, but the call is kept for the other addresses: `INADDR_LOOPBACK` is 127.0.0.1, 0x7f000001.

### TODO 4: `listen()`

```C
if (listen(listen_fd, BACKLOG) < 0) {
```

`BACKLOG` bounds the queue of connections that are complete and not yet accepted.

### TODO 5: `accept()`

```C
client_len = sizeof(client);
fd = accept(listen_fd, (struct sockaddr *)&client, &client_len);
```

`accept()` waits until there is a connection in the queue.
It fills in the address of the client, and `inet_ntop()` turns it into text.

### TODO 6: reading until the end

```C
while ((n = recv(fd, buf, sizeof(buf), 0)) > 0) {
	fwrite(buf, 1, n, stdout);
	fflush(stdout);
}
```

`recv()` returns 0 when the client has closed its side of the connection: `nc` ended with Ctrl+C, or `nc -N` at the end of its input.
Then the server closes its socket and goes back to `accept()`.

### Two clients

A second `nc` connects while the first one is still connected.
It gets no time, and the line it sends appears nowhere, until the first one leaves.
`ss` shows where both are:

```text
State  Recv-Q Send-Q Local Address:Port  Peer Address:Port
ESTAB  0      0          127.0.0.1:5000     127.0.0.1:59734
ESTAB  7      0          127.0.0.1:5000     127.0.0.1:59750
LISTEN 1      10           0.0.0.0:5000       0.0.0.0:*
```

The second connection is established: the kernel completed it, without the server.
The 7 bytes of `second\n` wait in its receive queue, and the listening socket has one connection in its queue (`Recv-Q` 1, of at most `BACKLOG`, 10, in `Send-Q`).
When the first client leaves, `accept()` returns the second connection, and the server reads the line that was waiting.

## References

* `man 2 socket`, `man 2 bind`, `man 2 listen`, `man 2 accept`
* `man 7 ip`: `struct sockaddr_in`, `INADDR_ANY`
* `man 3 htons`
* `man 7 socket`: `SO_REUSEADDR`
* `man 8 ss`
