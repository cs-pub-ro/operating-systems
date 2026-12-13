# Demo: Socket Operations

A request and a reply between a client and a server, three times.
The client sends `gogogo`, and the server sends it back in capitals.

| Demo | What it shows |
| --- | --- |
| [`unix/`](unix) | The exchange through a Unix socket: the six calls of a connection, with a path as the address. |
| [`net-stream/`](net-stream) | The same through a stream network socket (TCP): the same calls, with a port as the address. |
| [`net-dgram/`](net-dgram) | The same through a datagram network socket (UDP): no connection, and one socket in the server. |

All three servers go on serving clients until they are stopped with `Ctrl+C`.
The two network servers use port 4242, so run one at a time.
