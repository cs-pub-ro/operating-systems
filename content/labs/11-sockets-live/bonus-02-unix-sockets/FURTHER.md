# Going Further: UNIX Sockets

Optional.

## Things to try

1. **An address with no file**: on Linux, a path that starts with a 0 byte is an *abstract* address.
1. **Ask who the client is**: `getsockopt(fd, SOL_SOCKET, SO_PEERCRED, ...)`, on the socket that `accept()` returns, gives the process ID, user ID and group ID of the client.
1. **Two connected sockets with no file**: `socketpair(AF_UNIX, SOCK_STREAM, 0, fds)`.

## Questions to answer

* Why is a round trip faster over a UNIX socket than over TCP on the loopback address?
* Why is the difference smaller for 4,096 bytes?
* A server was killed with `kill -9`.
  What does a client get, and what does a new server get, if it does not remove the file?
* Who can connect to the socket?

## Discussion points

* **A UNIX socket is the choice for two processes on one machine**: databases and display servers offer one, next to TCP.
* **The file of the socket is a file**: it has an owner, permissions, and it is left behind by a process that dies.

## References

* `man 7 unix`
* `man 2 socketpair`
* `man 8 ss`: `-x`
