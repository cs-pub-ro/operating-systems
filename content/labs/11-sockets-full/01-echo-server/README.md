# Exercise 01: An Echo Server

**Tools:** GCC, Make, nc, cmp, strace

**Directory**: `01-echo-server/`

## Goal

Reference implementation of an echo server: it sends back to each client what the client sends, and prints it, one client at a time.
The calls are those of the first demo; the exercise is about what `send()` and `recv()` return.

## Background

```c
ssize_t send(int fd, const void *buf, size_t len, int flags);
ssize_t recv(int fd, void *buf, size_t len, int flags);
```

They are `write()` and `read()` with a fourth argument for flags, and they return the same way: a number of bytes, 0 for the end of the data (`recv()` only), or -1 with `errno`.

The server handles `SIGUSR1`, to print how many bytes it has echoed, and installs the handler without `SA_RESTART`.
A signal then interrupts the call that the server waits in, and the program sees it.
The report is printed by `check_report()`, outside the handler, where `fprintf()` is safe to call.

Files:

* `echo_server.c` - the solution.
* `test.sh` - text and 5 MiB of random bytes echoed and printed intact; `SIGUSR1` while the server waits in `recv()` and in `send()`; a client that leaves without reading; one client at a time; no socket left open.

## Build & Run

```console
make
./echo_server
```

```console
printf 'hello\nworld\n' | nc -N localhost 5000
```

```text
hello
world
```

The server prints the same two lines on its standard output, and on its standard error:

```text
[server] listening on port 5000
[server] client on socket 4
[server] socket 4 closed
```

## Results and Explanations

### TODO 1: `send_all()`

```C
while (done < len) {
	n = send(fd, buf + done, len - done, MSG_NOSIGNAL);
	if (n < 0) {
		if (errno == EINTR) {
			check_report();
			continue;
		}
		return -1;
	}
	done += n;
}
```

This is the `write_all()` of session 10's `tee`, with two additions.
`MSG_NOSIGNAL` keeps a client that has left from ending the server with `SIGPIPE`, and `EINTR` is retried.

`send()` returns as soon as the data is in the send buffer of the socket.
When the client does not read, its receive buffer fills, then the server's send buffer, and `send()` waits.
A signal that comes while it waits makes it return what it has copied so far.
The check with `sleep 10`, run under `strace`, shows it:

```text
sendto(4, "..."..., 4096, MSG_NOSIGNAL, NULL, 0) = 899
sendto(4, "..."..., 3197, MSG_NOSIGNAL, NULL, 0) = ? ERESTARTSYS (To be restarted if SA_RESTART is set)
sendto(4, "..."..., 3197, MSG_NOSIGNAL, NULL, 0) = ? ERESTARTSYS (To be restarted if SA_RESTART is set)
sendto(4, "..."..., 4096, MSG_NOSIGNAL, NULL, 0) = 4096
```

The first signal cut a send of 4,096 bytes to 899.
The loop sent the other 3,197, and the next two signals interrupted that `send()` before it had copied anything: `ERESTARTSYS` is what `strace` shows for a call that the program sees fail with `EINTR`.
The 8 MiB came back intact, and the standard output of the server was intact too.
A server with a single `send()` loses the 3,197 bytes, and with no `EINTR` check it closes the connection at the first signal.

### TODO 2: `serve()`

```C
for (;;) {
	n = recv(fd, buf, sizeof(buf), 0);
	if (n < 0) {
		if (errno == EINTR) {
			check_report();
			continue;
		}
		perror("recv");
		break;
	}

	if (n == 0)
		break;

	fwrite(buf, 1, n, stdout);
	fflush(stdout);

	if (send_all(fd, buf, n) < 0) {
		perror("send");
		break;
	}
	echoed += n;
}
```

`recv()` returns what has arrived, so the server echoes the data as it comes, and the client does not wait for a buffer to fill.
A client that is idle leaves the server in `recv()`, and `SIGUSR1` makes it fail with `EINTR`; the report is printed and the loop goes back to `recv()`.

### A client that leaves

A client that is killed while the server waits in `send()` resets the connection, and `send()` fails:

```text
send: Connection reset by peer
```

The server closes the socket and accepts the next client.
In these runs, the error was `ECONNRESET`, which raises no signal, so the server lived without `MSG_NOSIGNAL` too.
`SIGPIPE` comes with a `send()` on a connection that the kernel already knows to be closed, which is what happens in the second demo.

### One client at a time

A second client is answered when the first one leaves.
Its data waits in the receive buffer of its connection, which the kernel accepted on its own, as in the first demo.

## References

* `man 2 send`, `man 2 recv`
* `man 7 signal`: *Interruption of system calls and library functions by signal handlers*
* `man 2 sigaction`: `SA_RESTART`
* Lecture 11, part 04: *Socket Buffers*
