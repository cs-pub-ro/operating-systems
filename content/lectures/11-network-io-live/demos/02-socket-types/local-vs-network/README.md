# Demo: A Unix Socket and a Network Socket, Timed

A parent and its child send one byte back and forth 200,000 times.
The two processes are on this machine both times; the address is a path, or `127.0.0.1` and a port.
Guess the two times before running.

## Run

```console
make
./ping-pong unix
./ping-pong tcp
ping -c 3 <a host on another network>
```

## Ask

* Which kind of socket is faster, and by how much?
* Both processes are on the same machine.
  What does the byte go through on a network socket that it skips on a Unix socket?
* How does a round trip to another machine compare?
* Which lines of the source differ between the two variants?
