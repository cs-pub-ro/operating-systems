# Demo: A Sender That Nobody Listens To

A client sends 1 MiB to a server that has accepted the connection and does not receive.

## Goal

See that `send()` returns at once while there is room in the buffers of the socket, that it puts the caller to sleep when they are full, and that a `recv()` at the other end wakes it.

## Background

`send()` copies bytes into a buffer of the socket and returns.
It does not wait for the other process to call `recv()`.
The buffers have a limited size, so a sender that is faster than its receiver fills them.

The server listens on the Unix socket `full.socket`, accepts one connection and waits for ENTER before its first `recv()`.
After ENTER it receives until the client closes, and prints how much arrived.

The client sends 1 MiB in pieces of 1,024 bytes.
After each `send()` it prints the total so far, on the same line, and it remembers how long the longest `send()` took.

## Build and run

Three terminals, in this directory.

```console
make
./server                                   # first terminal
./client                                   # second terminal
ps -o pid,stat,wchan:22,cmd -C client      # third terminal, while the client is stopped
ss -xn | grep full.socket
```

Then press ENTER in the first terminal.

## Results and explanations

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

**The total stops at 95,232 bytes.**
Ninety-three calls returned at once, although the server had not received a byte.
The data is in the kernel, waiting.

**The 94th `send()` does not return.**

```text
$ ps -o pid,stat,wchan:22,cmd -C client
    PID STAT WCHAN                  CMD
 456575 S    sock_wait_for_wmem     ./client
```

The client is asleep, and `WCHAN` names the kernel function it sleeps in: it waits for write memory of the socket.
It uses no processor time.

`ss` shows where the bytes are.

```text
$ ss -xn | grep full.socket
u_str ESTAB 95232  0     full.socket 2105852     * 2105853
```

The third column is `Recv-Q`: 95,232 bytes wait in the receive queue of the server's socket.

**After ENTER, the server receives and the client goes on.**

```text
[client] 1048576 bytes sent
[client] done; the longest send() took 2.70 s
```

```text
[server] recv(4) = 0: the client closed the connection
[server] 1048576 bytes received, in 551 calls
```

One `send()` took as long as the server was left waiting, 2.70 seconds here.
The server asked for 65,536 bytes each time and made 551 calls for 1 MiB, so most calls returned less than it asked for: `recv()` returns what is there.
The last `recv()` returned 0, which is how the server learned that the client had closed.

**Why 95,232 and not 212,992.**
The limit is the send buffer of the client's socket, 212,992 bytes.
For a Unix socket the kernel counts against it the memory each message takes, which is the 1,024 bytes of data and the structure that describes them.
With pieces of 16,384 bytes the overhead is small, and 212,992 bytes go in before the client stops.

## Going further

* Change `CHUNK` to 16,384 and run again, then to 100.
  How many bytes go in before the client stops, each time?
* Print `SO_SNDBUF` in the client, double it with `setsockopt()`, and see where the client stops now.
* Stop the server with `Ctrl+C` while the client is asleep.
  How does the client end? Look at `echo $?`, and at `man 7 signal` under `SIGPIPE`.
* Make the client's socket non-blocking, with `fcntl(fd, F_SETFL, O_NONBLOCK)`.
  What does `send()` return when the buffers are full?
  This is how the `pipe-capacity` demo of lecture 10 counted.
* Do the same over a stream network socket to `127.0.0.1`.
  The limit is much larger and changes from run to run; `man 7 tcp` explains, under `tcp_wmem` and `tcp_rmem`.

## References

* `man 2 send`, under *DESCRIPTION*, on what happens when the message does not fit
* `man 7 socket`, under `SO_SNDBUF`
* `man 8 ss`, under `-m`
