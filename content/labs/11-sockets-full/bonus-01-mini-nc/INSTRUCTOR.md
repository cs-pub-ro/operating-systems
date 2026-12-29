# Instructor Notes: A Client Like nc

## Purpose

The client side of the session, for students who finish the core exercises: name resolution, a program that waits on two descriptors, and the end of one direction of a connection.

## Expected answers

* **TODO 1**: the loop over the list of `getaddrinfo()`, with `errno` kept, `freeaddrinfo()`, and the message.
* **TODO 2**: the `poll()` loop on the standard input and the socket.
* **TODO 3**: `shutdown(sock, SHUT_WR)` and the descriptor set to -1.

## Things students get wrong

* **`close()` instead of `shutdown()`**: the end of the echo is lost.
* **The standard input polled after its end**: `poll()` returns at once each time, and the client spins at 100% of a processor.
* **`perror()` after `getaddrinfo()`**: it does not set `errno`; the message is wrong.
* **The list not freed**, or freed before the loop.
* **Two `read()` calls for one `poll()`**: the second one blocks.

## Verified reference values

| Fact | Value |
| --- | --- |
| `printf 'one\ntwo\n' \| ./mini_nc localhost 5000`, echo server | both lines back, exit status 0 |
| `strace -e trace=shutdown` with an empty input | `shutdown(3, SHUT_WR) = 0` |
| `./mini_nc no-such-host.invalid 80` | `no-such-host.invalid: Name or service not known`, status 1 |
| `./mini_nc localhost 1` | `localhost port 1: Connection refused`, status 1 |
| `./mini_nc ::1 5000`, echo server on `0.0.0.0` | `::1 port 5000: Connection refused` |
| `nc -N -l` sending a file to a client whose input is already at its end | the file arrives cut short, with `mini_nc` and with `nc -N` alike |
| `make test` | seven checks, `PASSED`; the IPv6 check is skipped where there is no IPv6 |

## Practical notes

* `no.such.host` resolves to a real address; use a name under `.invalid` for the error.
* `localhost` resolves to `127.0.0.1` only on the Ubuntu machine the session was tested on; other distributions list `::1` too.
* The test needs OpenBSD `nc`: the GNU and Nmap versions take other options.
