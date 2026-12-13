# Demo: What `recv()` Returns

Three messages are sent with three calls and then received, first through a stream socket and then through a datagram socket.

## Goal

See that a stream socket delivers bytes with no borders between messages, that a datagram socket delivers whole messages, and that a `recv()` that returns 0 means the other end has closed.

## Background

The program uses `socketpair()` to get two connected sockets, so it needs no server and no address.
It sends `one`, `two` and `three` on one socket, and calls `recv()` on the other with a buffer of a chosen size.
Everything is sent before anything is received, so all the data is in the receive buffer when the first `recv()` is made.

## Build and run

```console
make
./boundaries
```

## Results and explanations

```text
$ ./boundaries
1. a stream socket (SOCK_STREAM)
   send("one") = 3
   send("two") = 3
   send("three") = 5
   recv(up to 4 bytes) = 4: "onet"
   recv(up to 32 bytes) = 7: "wothree"
   recv(up to 32 bytes) = 0: ""

2. a datagram socket (SOCK_DGRAM)
   send("one") = 3
   send("two") = 3
   send("three") = 5
   recv(up to 32 bytes) = 3: "one"
   recv(up to 32 bytes) = 3: "two"
   recv(up to 4 bytes) = 4: "thre"
```

**On the stream socket the three messages are eleven bytes.**
The first `recv()` took four of them, across the border between the first message and the second.
The second took the seven that were left, although it asked for 32.
`recv()` on a stream returns at least one byte and at most what was asked for, and the number has nothing to do with how the bytes were sent.

**The third `recv()` returned 0.**
The program had closed the sending socket.
Zero bytes means "the other end has closed, and there is nothing left", and a receiver must stop there.

**On the datagram socket each `recv()` returned one message.**
The borders set by `send()` were kept, and one call never returns parts of two messages.

**The last `recv()` asked for 4 bytes of a message of 5.**
It got `thre`, and the fifth byte is gone: the rest of a datagram that does not fit is thrown away.

A program that sends messages over a stream has to say where each message ends.
The two usual ways are a fixed-size header that holds the length of the message, and a character that ends it, such as the newline of HTTP headers.
The receiver calls `recv()` in a loop, and collects bytes until it has a whole message.

## Going further

* Write `recv_all(fd, buffer, count)`, which calls `recv()` until it has exactly `count` bytes or the other end closes.
  Use it to read the three messages of part 1 one by one, given their lengths.
* Send each message with a 4-byte length in front of it, and receive with `recv_all()`: the length first, then that many bytes.
* In part 2, call `recv()` once more after the third.
  What happens, and why is that different from part 1?
* Add the flag `MSG_PEEK` to a `recv()`.
  What does the next `recv()` return?
* The session 09 lab had a `write_all()`.
  Why is `send()` allowed to return less than it was asked to send, and when does it?

## References

* `man 2 recv`, under *RETURN VALUE* and `MSG_PEEK`, `MSG_WAITALL`, `MSG_TRUNC`
* `man 2 socketpair`
* Stevens, Fenner and Rudoff, *UNIX Network Programming, Volume 1*, section 3.9, the `readn()` and `writen()` functions
