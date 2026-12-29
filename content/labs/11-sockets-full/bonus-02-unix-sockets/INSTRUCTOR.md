# Instructor Notes: UNIX Sockets

## Purpose

The same server on another family of sockets: what changes is the address and its life on the file system, and the cost of a message.
The measurement is the part worth discussing: students usually expect TCP on `localhost` to cost nothing.

## Expected answers

* **TODO 1**: `socket(AF_UNIX, ...)`, `unlink()` with `ENOENT` allowed, `bind()`, `listen()`, the message.
* **TODO 2**: `unlink(path)` after the loop, when `path` is set.
* **TODO 3**: `socket()` and `connect()` with the path in the message.

## Things students get wrong

* **`sizeof(struct sockaddr_in)`** passed to `bind()` for a `sockaddr_un`.
* **No `unlink()` before `bind()`**: the second run fails with *Address already in use*.
* **The file removed by the handler**, with `unlink()` in the signal handler: it works, but the program should do as little as possible there; the flag is enough.
* **Comparing one run of each**: the times vary by a few microseconds; three runs each.

## Verified reference values

| Fact | Value |
| --- | --- |
| `ls -l echo.sock` | `srwxrwxr-x` |
| `ss -xl` | `u_str LISTEN` |
| Round trip, 64 bytes | UNIX 6.9 to 9.4 µs, TCP 20.0 to 21.2 µs |
| Round trip, 4,096 bytes | UNIX 11.8 to 12.1 µs, TCP 24.3 to 24.9 µs |
| `chmod 0 echo.sock`, then `connect()` | `Permission denied` |
| Ctrl+C | `[server] stopped`, the file removed |
| `kill -9`, then a client | `Connection refused`; the file is left |
| A server without the `unlink()` before `bind()`, after `kill -9` | `bind: Address already in use`, status 1 |
| `make test` | nine checks, `PASSED` |

## Practical notes

* `nc -U` is OpenBSD `nc`.
