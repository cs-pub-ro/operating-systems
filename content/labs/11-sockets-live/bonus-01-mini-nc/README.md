# Bonus 01: A Client Like nc

**Tools:** GCC, Make, nc, cmp

**Directory**: `bonus-01-mini-nc/`

## Goal

Write `mini_nc <host> <port>`: a TCP client that sends its standard input to the server and prints what the server sends.
After this exercise you will be able to connect to a server by name, wait on two descriptors at once, and close one direction of a connection.

## Background

* **`getaddrinfo()`** turns a name and a port into a list of addresses, IPv4 or IPv6, each ready for `socket()` and `connect()`.
  A name can have several addresses, and a client tries them in turn.
  It returns its own error codes, which `gai_strerror()` describes; it does not set `errno`.
* **`poll()`** waits on several descriptors at once, and returns when one of them is ready.
  The client has two: its standard input, and the socket.
  A `read()` on the first would wait while the server has something to print, and a `recv()` on the second while the user types.
* **`shutdown(sock, SHUT_WR)`** closes the sending direction only.
  The server's `recv()` returns 0, and the server can still send.
  An echo server needs this: it closes the connection only after it has seen the end of the input, and it may still have data to send back.

The skeleton connects to no one, and its loop sends the whole input before it reads anything.

## Your Task

Open `mini_nc.c` and complete the three TODOs.

1. **Connect**: try each address that `getaddrinfo()` returns, until one works.
1. **Wait on both sides** with `poll()`, and copy in both directions.
1. **At the end of the input**, call `shutdown()`, and go on until the server closes the connection.

## Build & Run

Start your echo server from exercise 01 or 02, then:

```console
make
./mini_nc localhost 5000
```

## Check Your Work

* What you type comes back, line by line, as with `nc`.
* A binary file comes back intact through the echo server: `./mini_nc localhost 5000 < /usr/bin/ls | cmp - /usr/bin/ls`.
  The client ends by itself at the end.
* Talk to `nc` as the server: `nc -l 6000` in one terminal, `./mini_nc localhost 6000` in another.
  Type in both.
* Try a name that does not exist, `no-such-host.invalid`, and a port with no server.
  Check the messages and `echo $?`.
* Connect to `::1`, the IPv6 loopback address, port 5000.
  Explain the result, with `ss -tln`.
