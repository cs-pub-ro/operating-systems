# Bonus 02: UNIX Sockets

**Tools:** GCC, Make, nc, ss

**Directory**: `bonus-02-unix-sockets/`

## Goal

Reference implementation of the echo server on a UNIX socket as well as on TCP, and of `pingpong`, which measures a round trip on either.
It shows what changes with a socket whose address is a file name: the calls are the same, the address and its life are different.

## Background

```c
struct sockaddr_un {
	sa_family_t sun_family;		/* AF_UNIX */
	char sun_path[108];		/* the path, ending in a 0 byte */
};
```

`bind()` creates a file of type socket at `sun_path`, and `connect()` opens it.
The kernel then joins the two sockets directly: no packets, no network protocol.

Files:

* `echo_server.c` - the server, `tcp <port>` or `unix <path>`; it ends on `SIGINT` and `SIGTERM`, and removes the socket file.
* `pingpong.c` - the client that measures: a message of `size` bytes, sent and received back `count` times.
* `test.sh` - the socket file, round trips of 64 bytes and of 64 KiB, a file without permissions, the file removed on `SIGINT` and `SIGTERM`, a restart after `kill -9`, a path that is too long, and the same server on TCP; the times are printed, not checked.

## Build & Run

```console
make
./echo_server unix echo.sock
```

```console
./pingpong unix echo.sock
./pingpong unix echo.sock 20000 4096
```

```text
unix: 100000 round trips of 64 bytes in 0.699 s, 7.0 us each
unix: 20000 round trips of 4096 bytes in 0.235 s, 11.8 us each
```

and with `./echo_server tcp 5000`:

```console
./pingpong tcp 5000
./pingpong tcp 5000 20000 4096
```

```text
tcp: 100000 round trips of 64 bytes in 2.051 s, 20.5 us each
tcp: 20000 round trips of 4096 bytes in 0.498 s, 24.9 us each
```

The times vary from run to run: for 64 bytes, from 6.9 to 9.4 µs over the UNIX socket, and from 20.0 to 21.2 µs over TCP, on the machine the session was tested on.

## Results and Explanations

### TODO 1: `listen_unix()`

```C
fd = socket(AF_UNIX, SOCK_STREAM, 0);
...
if (unlink(path) < 0 && errno != ENOENT) {
	perror(path);
	goto fail;
}
if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
```

The path has to fit in `sun_path` with its 0 byte, 107 characters at most.
The given code refuses a longer one: copied without the check, it would overflow `sun_path`, and cut short, it would name another file.

A file left at the path by a server that was killed makes `bind()` fail, even though nobody listens on it:

```text
bind: Address already in use
```

A client that connects to that file gets `Connection refused`.
The server removes it before `bind()`.
This also removes a socket file of a server that is still running, whose clients can then no longer connect to it, so a real server checks first, or keeps its file in a directory that only it uses.

### TODO 2: removing the file at the end

```C
close(listen_fd);
if (path != NULL && unlink(path) < 0)
	perror(path);
```

The handler of `SIGINT` and `SIGTERM` sets a flag, and the call that the server waits in fails with `EINTR`; the loop sees the flag and ends, and `main()` removes the file and prints `[server] stopped`.
`kill -9` cannot be handled, and leaves the file.

### TODO 3: `connect_unix()`

```C
fd = socket(AF_UNIX, SOCK_STREAM, 0);
...
if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
	perror(path);
```

### The file

```console
ls -l echo.sock
ss -xlp
```

The type in `ls -l` is `s`, with the permissions `srwxrwxr-x` here, and `ss -xl` lists a `u_str` socket in `LISTEN`.
After `chmod 0 echo.sock`, `connect()` fails with `Permission denied`: a client needs write permission on the file.
A TCP port has no owner, and any local process can connect to it.

### The times

A round trip over the UNIX socket took 7 µs for 64 bytes, and 20 µs over TCP on the loopback address, about three times as long.
For 4,096 bytes, 12 µs and 25 µs.

TCP on the loopback address still builds segments, with headers and acknowledgements, and passes them through the loopback device.
A UNIX socket copies the data from one socket buffer to the other.
The difference is a cost for each message more than for each byte: it stays about the same when the message grows, and the ratio falls.

## References

* `man 7 unix`
* `man 2 bind`, `man 2 unlink`
* `man 8 ss`
