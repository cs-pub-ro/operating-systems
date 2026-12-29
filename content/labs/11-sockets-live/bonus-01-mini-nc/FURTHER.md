# Going Further: A Client Like nc

Optional.

## Things to try

1. **Two threads instead of `poll()`**: one copies the standard input to the socket, the other the socket to the standard output.
1. **A time limit**: end after `-w <seconds>` with nothing to read, as `nc -w` does.
1. **A server mode**: `./mini_nc -l <port>` waits for one connection, then copies in both directions.

## Questions to answer

* Why does `getaddrinfo()` return a list?
* Without `shutdown()`, what does `./mini_nc localhost 5000 < file` do with the echo server?
* Why not `close()` the socket at the end of the input?
* `./mini_nc ::1 5000` is refused, and `./mini_nc 127.0.0.1 5000` works.
  Why?

## Discussion points

* **`poll()` replaces a thread for each descriptor that the program waits on**, at the price of a loop that handles whatever is ready.
* **A connection has two directions, and each one ends separately.**

## References

* `man 3 getaddrinfo`, `man 3 gai_strerror`
* `man 2 poll`
* `man 2 shutdown`
* `man 1 nc`
