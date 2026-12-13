# Demo: A Unix Socket and a Network Socket, Timed

One program that sends a byte back and forth between a parent and its child, over a Unix socket or over a network socket to the loopback address.

## Goal

See that the same exchange costs more through the networking stack than through a Unix socket, even when both processes are on the same machine, and that the program changes only the address.

## Background

The parent is the server: it binds a socket, listens, and accepts one connection.
The child is the client: it connects, then sends one byte and waits for it to come back, 200,000 times.

`./ping-pong unix` uses a Unix socket bound to the path `ping-pong.socket`.
`./ping-pong tcp` uses a stream network socket bound to port 4242, and the client connects to `127.0.0.1`.
The function `make_address()` is the only place where the two differ.

For the network socket the program sets `TCP_NODELAY`, which tells the kernel to send each byte at once and not to wait for more bytes to put in the same packet.

## Build and run

```console
make
./ping-pong unix
./ping-pong tcp
ping -c 3 <a host on another network>
```

## Results and explanations

```text
$ ./ping-pong unix
unix socket: 200000 round trips in 0.57 s, 2.9 microseconds each
$ ./ping-pong tcp
tcp  socket: 200000 round trips in 1.01 s, 5.1 microseconds each
```

A round trip is two `send()` calls, two `recv()` calls and two switches between the processes, and it takes about 3 microseconds over a Unix socket.
Over the network socket it takes about 5.

On a Unix socket the kernel copies the byte into the receive queue of the other socket and wakes the other process.
On a network socket, even on the loopback address, the byte is wrapped in a TCP segment and an IP packet, with addresses, sequence numbers and a checksum, handed to the loopback network device, and unwrapped again on the way up.
An acknowledgment travels back for each one.
The difference between the two timings is the cost of that road.

A real network adds the travel.

```text
$ ping -c 3 1.1.1.1
rtt min/avg/max/mdev = 4.091/4.668/5.339/0.513 ms
```

About 5 milliseconds to a server on the Internet, from the machine these numbers were taken on: a thousand times the round trip on the same machine.
Past the network card the time is decided by the distance and by the network, and no change to the program shortens it.

## Going further

* Run each variant three times.
  How much do the numbers move, and does the order ever change?
* Remove the two `no_delay()` calls and run `./ping-pong tcp` again.
  Does it change, for an exchange where each side waits for the other?
  Look up *Nagle's algorithm*.
* Change the exchange from 1 byte to 64 KiB each way, and compute megabytes per second for the two kinds of socket.
* Add a third variant that uses `socketpair()` and no address at all.
  How does it compare with `unix`?
* Run `strace -c ./ping-pong unix` and `strace -c ./ping-pong tcp`.
  The system calls are the same and their number is the same; where does the extra time go?

## References

* `man 7 unix`, `man 7 tcp` under `TCP_NODELAY`
* `man 8 ping`
