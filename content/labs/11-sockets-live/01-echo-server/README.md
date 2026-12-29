# Exercise 01: An Echo Server

**Tools:** GCC, Make, nc, cmp, strace

**Directory**: `01-echo-server/`

## Goal

Write an echo server: it sends back to the client everything the client sends, and prints it.
After this exercise you will be able to send and receive on a TCP connection, and handle every value that `send()` and `recv()` return.

## Background

The listening socket and the loop around `accept()` are given: they are the calls of the first demo.
What is left is the conversation on the socket that `accept()` returns.

* `recv()` returns what has arrived, as soon as something has, which may be less than the buffer holds.
  It returns 0 when the client has closed its side of the connection.
* `send()` copies the data into the send buffer of the socket, and returns how many bytes it took.
  When the buffer is nearly full, that can be fewer than you asked for, and you have to send the rest.
* `send()` to a client that has left raises `SIGPIPE`, which ends the server.
  With the flag `MSG_NOSIGNAL`, it fails with `EPIPE` instead.

The server handles `SIGUSR1`: `kill -USR1 <pid>` makes it print how many bytes it has echoed.
The handler is installed without `SA_RESTART`, so a `recv()` or a `send()` that the signal interrupts returns to your code.
If it had not transferred anything yet, it fails with `EINTR`, which is not an error: call it again.
If it had, it returns the number of bytes.

## Your Task

Open `echo_server.c` and complete the two TODOs.

1. **Write `send_all()`**: `send()` in a loop until all the bytes are sent, with `MSG_NOSIGNAL`, and `EINTR` retried.
1. **Write `serve()`**: receive, print, send back, until `recv()` returns 0.

## Build & Run

```console
make
./echo_server
```

and, in a second terminal:

```console
nc localhost 5000
```

## Check Your Work

* What you type in `nc` comes back, and appears in the server's terminal.
* A binary file comes back intact.
  Start the server with its output in a file, `./echo_server > out.bin`, then run `nc -N localhost 5000 < /usr/bin/ls | cmp - /usr/bin/ls`, and compare `out.bin` too.
* Send `SIGUSR1` while a client is connected and idle: `kill -USR1 $(pgrep echo_server)`.
  The report is printed and the connection goes on.
* Make the signal arrive while `send()` waits.
  Run the server as `strace -e trace=sendto -o trace.txt ./echo_server > out.bin`, and a client that reads nothing for 10 seconds:

  ```console
  head -c 8M /dev/urandom > in.bin
  nc -N localhost 5000 < in.bin | (sleep 10; cat > back.bin)
  ```

  In those 10 seconds, send `SIGUSR1` a few times.
  Check `back.bin` and `out.bin` against `in.bin`, stop the server, and find in `trace.txt` a `sendto` that returned fewer bytes than it was given, and one that was interrupted.
* Start the server as `./echo_server > /dev/null`, run `cat /dev/zero | nc localhost 5000 > /dev/null`, and end `nc` with Ctrl+C.
  The server goes on.
* Connect two clients.
  Explain when the second one gets its echo.
