# Going Further: A Client Like nc

With answers.

## Things to try

1. **Two threads instead of `poll()`**: one copies the standard input to the socket, the other the socket to the standard output.

   The first thread calls `shutdown()` at the end of the input and ends.
   The second ends when `recv()` returns 0, and the main thread waits for it with `pthread_join()` and exits, which also ends the first one if it is still waiting in `read()`.
1. **A time limit**: end after `-w <seconds>` with nothing to read, as `nc -w` does.

   The last argument of `poll()` is a time in milliseconds; `poll()` returns 0 when it passes with nothing ready.
1. **A server mode**: `./mini_nc -l <port>` waits for one connection, then copies in both directions.

   `socket()`, `bind()`, `listen()` and one `accept()`, then the same loop on the socket that `accept()` returns.

## Questions to answer

* Why does `getaddrinfo()` return a list?

  **Answer:** A name can have several addresses: an IPv6 and an IPv4 one, or several servers for one service.
  The client tries them in the order of the list, which puts the addresses most likely to work first.

* Without `shutdown()`, what does `./mini_nc localhost 5000 < file` do with the echo server?

  **Answer:** It never ends.
  The client has sent everything and waits for the server, and the server has echoed everything and waits for more.
  Nobody has told the server that nothing more will come.

* Why not `close()` the socket at the end of the input?

  **Answer:** `close()` ends both directions, and the echo of the last bytes may still be on its way.
  It would be lost: the kernel would answer it with a reset.

* `./mini_nc ::1 5000` is refused, and `./mini_nc 127.0.0.1 5000` works.
  Why?

  **Answer:** The echo server has an IPv4 socket, bound to `0.0.0.0`; `ss -tln` shows it.
  Nothing listens on port 5000 of `::1`.
  A server that wants both creates an `AF_INET6` socket bound to `::`, which also accepts IPv4 clients unless `IPV6_V6ONLY` is set, or two sockets.

## Discussion points

* **`poll()` replaces a thread for each descriptor that the program waits on**, at the price of a loop that handles whatever is ready.
* **A connection has two directions, and each one ends separately.**

## References

* `man 3 getaddrinfo`, `man 3 gai_strerror`
* `man 2 poll`
* `man 2 shutdown`
* `man 1 nc`
