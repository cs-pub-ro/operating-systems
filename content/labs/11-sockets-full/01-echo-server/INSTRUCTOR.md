# Instructor Notes: An Echo Server

## Purpose

The first exercise the students write on their own, and the one where they meet partial sends and `EINTR`.
Both are rare in normal use, so the exercise provokes them with `SIGUSR1` and a client that does not read.

## Expected answers

* **TODO 1**: the loop of `send_all()`, with `MSG_NOSIGNAL`, `EINTR` retried and `check_report()` called.
* **TODO 2**: the `recv()` loop, `EINTR` retried, 0 as the end, `fwrite()` and `fflush()`, `send_all()`, the count.

## Things students get wrong

* **One `send()` without a loop.**
  Every check passes except the one with the signal during `send()`, where 16 KiB of 8 MiB were missing in the test.
* **`EINTR` treated as an error**: the connection is closed at the first `SIGUSR1`.
* **`send(fd, buf, len, ...)` in the loop**, without `+ done` and `- done`: the start of the buffer is sent twice.
* **`send(fd, buf, sizeof(buf), ...)`** in `serve()`: the whole buffer is echoed, with old bytes after the new ones.
* **No `fflush()`**: `out.bin` is short when the server is ended with Ctrl+C.
* **`printf("%s", buf)`**: stops at the first 0 byte of a binary file, and reads past the end of the data.

## Verified reference values

| Fact | Value |
| --- | --- |
| `printf 'hello\nworld\n' \| nc -N localhost 5000` | both lines back; `[server] 12 bytes echoed` after `SIGUSR1` |
| 3 MiB through `nc -N` | intact; 3,145,740 bytes echoed in all, with the 12 |
| `SIGUSR1` during a blocked `send()` | `sendto(..., 4096, ...) = 899`, then two `ERESTARTSYS`, then the rest; data intact |
| `ss -tn` while `send()` waits | server side `Send-Q` 108,544, client side `Recv-Q` 63,488, on one run |
| `SA_RESTART` | no report at all |
| A client killed while the server waits in `send()` | `send: Connection reset by peer`, the server goes on, with or without `MSG_NOSIGNAL` |
| `make test` | ten checks, `PASSED` |

## Practical notes

* `strace -p` on a running server is refused on Ubuntu (`ptrace_scope` is 1); start the server under `strace` instead.
  To stop it, end the server, not `strace`: `strace` detaches on SIGTERM and leaves the server running.
* The server prints what it echoes; with a binary file, start it with `> out.bin` or `> /dev/null`, or the terminal fills with garbage.
* `pgrep echo_server` also finds `echo_server` of bonus 02 if it runs.
