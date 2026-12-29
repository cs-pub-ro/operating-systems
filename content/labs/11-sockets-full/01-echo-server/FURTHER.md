# Going Further: An Echo Server

With answers.

## Things to try

1. **Restart the interrupted calls**: set `sa_flags` to `SA_RESTART` in `install_handler()`, and send `SIGUSR1` again, to an idle client and during a long `send()`.

   No report is printed.
   With `SA_RESTART`, the kernel starts `recv()` and `accept()` again by itself after the handler, and the program never sees `EINTR`.
   `check_report()` is called only where `EINTR` is handled, so it is never called.
   A `send()` that had sent part of its data still returns early, with the count, since it cannot be restarted from the start.
1. **Look at the buffers** while `send()` waits, in the check with `sleep 10`: `ss -tn 'sport = :5000 or dport = :5000'`.

   The server's side of the connection has a full `Send-Q`, data that the client's side has not taken yet, and the client's side has a full `Recv-Q`, data that `nc` has not read.
   On one run: 108,544 bytes and 63,488 bytes.
   `nc` has stopped reading because its standard output, a pipe to `sleep 10; cat`, is full.
   Each buffer that fills stops the writer before it, up to the server.
1. **Remove `MSG_NOSIGNAL`**, and end clients in the middle of a transfer.

   The server is hard to kill this way.
   A client that is killed while the server waits in `send()` resets the connection, and the `send()` fails with `ECONNRESET`, which raises no signal.
   `SIGPIPE` comes with a `send()` on a connection that the kernel already knows to be closed, which is what the server of the second demo does: it only sends, so its second `send()` after the client leaves ends it.
   The flag is there for the case that is rare, and a server ends on it once.
1. **Count the system calls**: `strace -c -f ./echo_server > /dev/null`, then send a file of a few megabytes.

   The `recvfrom` calls are more numerous than the size divided by `BUFFER_SIZE`: `recv()` returns what has arrived, and `nc` sends in pieces.
   Each `recvfrom` is followed by at least one `sendto`.

## Questions to answer

* `recv()` returned 1,000 bytes, and the client had sent 4,000 with one `send()`.
  Is the rest lost?

  **Answer:** No.
  TCP is a stream: the other 3,000 bytes come with the next calls.
  The 4,000 bytes of one `send()` are not a message that arrives whole.

* Why `fflush()` after each `fwrite()`?

  **Answer:** When the standard output is a file or a pipe, the C library keeps up to 4 KiB in its buffer before it writes.
  The server ends with Ctrl+C, which does not flush the buffer, so the end of `out.bin` would be lost, and the output would also come late on a pipe.

* What does `EINTR` say about what the call did?

  **Answer:** That it did nothing: it was waiting when the handler ran, and returned without transferring anything.
  Calling it again is correct.
  If it had transferred something, it would return the count instead.

* The server listens on port 5000.
  Which port does the client use, and who chose it?

  **Answer:** A port that the kernel picks at `connect()`, from the range in `/proc/sys/net/ipv4/ip_local_port_range`, such as 59734 in `ss -tn`.
  A connection is identified by the four numbers: the two addresses and the two ports.

## Discussion points

* **A stream keeps no borders.**
  A program that reads a stream decides where a message ends: here every byte is passed on, so it does not matter, and exercise 03 needs lines.
* **`send()` returning does not mean that the client got the data.**
  It means that the kernel has it, in the send buffer of the socket.
* **A signal interrupts the calls that wait.**
  A program that installs a handler either uses `SA_RESTART`, or handles `EINTR` everywhere it waits.

## References

* `man 2 send`, `man 2 recv`: the return values, `MSG_NOSIGNAL`
* `man 7 signal`: *Interruption of system calls and library functions by signal handlers*
* `man 8 ss`
* Lecture 11, part 04: *What the calls return*
