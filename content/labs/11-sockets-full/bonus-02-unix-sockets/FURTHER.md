# Going Further: UNIX Sockets

With answers.

## Things to try

1. **An address with no file**: on Linux, a path that starts with a 0 byte is an *abstract* address.

   `bind()` creates no file, so there is nothing to remove at the end and no stale file at startup.
   There are no permissions either: any process of the same network namespace can connect.
   `ss -xl` shows the name with a `@` in front.
   This is Linux only.
1. **Ask who the client is**: `getsockopt(fd, SOL_SOCKET, SO_PEERCRED, ...)`, on the socket that `accept()` returns, gives the process ID, user ID and group ID of the client.

   The kernel fills them in at `connect()`, and the client cannot change them.
   A server can serve some users and refuse others, which a TCP server cannot do by the address of its client.
1. **Two connected sockets with no file**: `socketpair(AF_UNIX, SOCK_STREAM, 0, fds)`.

   It works as a pipe that carries data in both directions, between a process and its child.
   The `bc` conversation of session 10, which needed two pipes, needs one pair.

## Questions to answer

* Why is a round trip faster over a UNIX socket than over TCP on the loopback address?

  **Answer:** Over TCP, the data still goes through the network stack: segments with headers, acknowledgements, and the loopback device.
  Over a UNIX socket, the kernel copies the data from one socket to the other.
  On the machine the session was tested on, 7 µs against 20 µs for 64 bytes.

* Why is the difference smaller for 4,096 bytes?

  **Answer:** 12 µs against 25 µs, on the same machine.
  Copying 4 KiB costs the same in both, and it adds the same to both.
  What TCP adds is a cost for each message, more than for each byte.

* A server was killed with `kill -9`.
  What does a client get, and what does a new server get, if it does not remove the file?

  **Answer:** The client gets `Connection refused`: the file is there, and nobody listens on it.
  The server gets `Address already in use` from `bind()`, which has to create the file.

* Who can connect to the socket?

  **Answer:** Whoever has write permission on the file, and search permission on the directories on its path.
  The permissions of the file come from the umask of the server: `srwxrwxr-x` with a umask of 002.

## Discussion points

* **A UNIX socket is the choice for two processes on one machine**: databases and display servers offer one, next to TCP.
* **The file of the socket is a file**: it has an owner, permissions, and it is left behind by a process that dies.

## References

* `man 7 unix`
* `man 2 socketpair`
* `man 8 ss`: `-x`
