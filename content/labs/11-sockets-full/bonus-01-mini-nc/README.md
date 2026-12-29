# Bonus 01: A Client Like nc

**Tools:** GCC, Make, nc, cmp

**Directory**: `bonus-01-mini-nc/`

## Goal

Reference implementation of `mini_nc <host> <port>`, a TCP client that sends its standard input to the server and prints what the server sends, like `nc -N`.
It is the client side of the session: a connection by name, two directions at once, and the end of one direction.

## Background

* `getaddrinfo()` resolves a name and a service to a list of addresses, each with the family, type and protocol for `socket()`, and the address for `connect()`.
  `AF_UNSPEC` in the hints asks for IPv4 and IPv6 both.
* `poll()` takes an array of descriptors, each with the events to wait for, and returns when one or more is ready; `revents` says which.
* `shutdown(fd, SHUT_WR)` sends the end of the data in one direction.
  The peer's `recv()` returns 0, and the other direction stays open.

Files:

* `mini_nc.c` - the solution.
* `test.sh` - against `nc -l`: 3 MiB in each direction, a line each way on one connection, IPv6, a name, a name that does not exist, a port with no server.

## Build & Run

With the echo server of exercise 01 on port 5000:

```console
make
printf 'one\ntwo\n' | ./mini_nc localhost 5000
```

```text
one
two
```

```console
./mini_nc no-such-host.invalid 80
./mini_nc localhost 1
```

```text
no-such-host.invalid: Name or service not known
localhost port 1: Connection refused
```

Both end with exit status 1.

## Results and Explanations

### TODO 1: trying each address

```C
for (ai = list; ai != NULL; ai = ai->ai_next) {
	fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
	if (fd < 0) {
		error = errno;
		continue;
	}
	if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0)
		break;
	error = errno;
	close(fd);
	fd = -1;
}

freeaddrinfo(list);
```

The loop does not care whether an address is IPv4 or IPv6: the list says which family each one is, and how long its address is.
`errno` is kept from the last failure, since `close()` could change it, and the message names the host and the port.
A name that does not resolve is reported by `getaddrinfo()` itself, with `gai_strerror()`.

`no-such-host.invalid` is used for the test because `.invalid` is reserved and never resolves.
A name that looks made up may exist: `no.such.host` resolved to a real address on the machine the session was tested on.

### TODO 2: `poll()`

```C
fds[0].fd = STDIN_FILENO;
fds[0].events = POLLIN;
fds[1].fd = sock;
fds[1].events = POLLIN;

for (;;) {
	if (poll(fds, 2, -1) < 0) {
		...
	}
	if (fds[0].revents & (POLLIN | POLLHUP | POLLERR)) {
		/* read() from the standard input, send to the socket */
	}
	if (fds[1].revents & (POLLIN | POLLHUP | POLLERR)) {
		/* recv() from the socket, write to the standard output */
	}
}
```

The skeleton's two loops send the whole input before they read anything.
Typed at a terminal, nothing comes back until Ctrl+D.
With a large input and an echo server, the two sides block: the server's `send()` waits for the client to read, and the client's `send()` waits for the server to read.

`poll()` waits for both descriptors, and each turn of the loop handles what is ready, with one `read()` or one `recv()`, which do not block when `poll()` said there is something.
`POLLHUP` on the standard input comes when it is a pipe whose writer has closed; the next `read()` returns what is left, then 0.

### TODO 3: `shutdown()`

```C
if (n == 0) {
	shutdown(sock, SHUT_WR);
	fds[0].fd = -1;
}
```

Without it, `./mini_nc localhost 5000 < /usr/bin/ls` with the echo server never ends: the client has sent everything and waits, and the server has echoed everything and waits.
After `shutdown()`, the server's `recv()` returns 0, the server closes, and the client's `recv()` returns 0.
A negative descriptor is skipped by `poll()`, so the standard input is not polled again; at its end it would be ready for ever.

### Against `nc -l`

`nc -l 6000` is a server that prints what it receives and sends what is typed in its terminal.
Both directions work at the same time.
`nc -l` ends when its client closes its side, so a test that sends a file from `nc -l` to `mini_nc` keeps the client's input open (`sleep 3 | ./mini_nc ...`): with its input at the end at once, `mini_nc` closes its side, and `nc -l` stops before it has sent the whole file.

### `::1`

`./mini_nc ::1 5000` gets `Connection refused` from the echo server, which has an IPv4 socket on `0.0.0.0`.
On this machine, `localhost` has only the IPv4 address; where it also has `::1`, the client tries that one first, is refused, and goes on to `127.0.0.1`.

## References

* `man 3 getaddrinfo`
* `man 2 poll`
* `man 2 shutdown`
* `man 1 nc`
