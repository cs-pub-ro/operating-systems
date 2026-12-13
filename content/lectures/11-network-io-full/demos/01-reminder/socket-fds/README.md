# Demo: A Socket Is a Descriptor

A program that creates five sockets of three kinds, and looks at them as entries of its descriptor table.

## Goal

See that a socket is held as a file descriptor like any other channel, that it has a buffer for each direction, and that a connected pair of sockets carries data both ways.

## Background

`socket(family, type, 0)` creates a socket and returns a descriptor.
The family is `AF_UNIX` for a Unix socket and `AF_INET` for a network socket; the type is `SOCK_STREAM` or `SOCK_DGRAM`.
A socket created this way is not connected to anything yet.

`socketpair()` creates two sockets that are already connected to each other and returns both descriptors.
It is to sockets what `pipe()` is to pipes, and like a pipe it is shared with another process through `fork()`.

`getsockopt()` with `SO_SNDBUF` and `SO_RCVBUF` returns the sizes of the two buffers of a socket.

## Build and run

```console
make
./socket-fds
```

## Results and explanations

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

**The descriptors are 3 to 7**, the lowest free entries, in the order of the calls.
This is the rule of lecture 09, and `socket()` follows it as `open()` and `pipe()` do.

**Every socket has two buffers**, and it has them from the moment it is created.
The sizes are limits on how much may wait in each direction.
A stream network socket starts with a smaller send buffer and the kernel grows it while the connection is in use; the defaults are in `/proc/sys/net/core/wmem_default`, `/proc/sys/net/core/rmem_default`, `/proc/sys/net/ipv4/tcp_wmem` and `/proc/sys/net/ipv4/tcp_rmem`.

**In `/proc` a socket is `socket:[N]`.**
It has no path, because the descriptor does not lead to a file.

**One pair carries both directions.**
`ping` was sent on 6 and received on 7, and `pong` was sent on 7 and received on 6.
A pipe would have delivered the second message to the process that wrote it.

## Going further

* Replace `send()` and `recv()` with `write()` and `read()` in part 4.
  Does anything change?
* Call `send()` on descriptor 3, the Unix socket that is not connected.
  What is the error?
* Ask for a larger buffer with `setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &size, sizeof(size))` and read the size back.
  Why is the value returned twice the one that was set? `man 7 socket` says.
* Add `fork()` after `socketpair()`, close one end in each process, and exchange the two messages between the parent and the child.
  This is the request and reply of lecture 10's pipe demo, with one channel in place of two.

## References

* `man 2 socket`, `man 2 socketpair`
* `man 7 socket`, under `SO_SNDBUF` and `SO_RCVBUF`
* `man 7 tcp`, under `tcp_rmem` and `tcp_wmem`
