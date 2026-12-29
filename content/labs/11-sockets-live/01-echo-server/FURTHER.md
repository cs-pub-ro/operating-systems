# Going Further: An Echo Server

Optional.

## Things to try

1. **Restart the interrupted calls**: set `sa_flags` to `SA_RESTART` in `install_handler()`, and send `SIGUSR1` again, to an idle client and during a long `send()`.
1. **Look at the buffers** while `send()` waits, in the check with `sleep 10`: `ss -tn 'sport = :5000 or dport = :5000'`.
1. **Remove `MSG_NOSIGNAL`**, and end clients in the middle of a transfer.
1. **Count the system calls**: `strace -c -f ./echo_server > /dev/null`, then send a file of a few megabytes.

## Questions to answer

* `recv()` returned 1,000 bytes, and the client had sent 4,000 with one `send()`.
  Is the rest lost?
* Why `fflush()` after each `fwrite()`?
* What does `EINTR` say about what the call did?
* The server listens on port 5000.
  Which port does the client use, and who chose it?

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
