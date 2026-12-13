# Demo: What `recv()` Returns

Three messages, `one`, `two` and `three`, are sent with three calls and then received.
First through a stream socket, then through a datagram socket.
Say what the first `recv()` returns before running.

## Run

```console
make
./boundaries
```

## Ask

* On the stream socket, what did the `recv()` that asked for 4 bytes get?
  Whose bytes are they?
* The next one asked for 32. Why did it get 7?
* What does a `recv()` that returns 0 mean?
* On the datagram socket, what did the last `recv()` lose?
* How would a program that sends messages over a stream find where each one ends?
