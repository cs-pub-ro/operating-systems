# Demo 01: A Server That Tells the Time

**Directory**: `demo-01-time-server/`

A TCP server is made of four calls.
`socket()` creates the socket, `bind()` gives it an address and a port, `listen()` makes it wait for connections, and `accept()` takes one connection and returns a new socket for it.
This demo writes them for a server that sends each client the time, then prints what the client sends, until the client closes the connection.
It serves one client at a time.

With the teaching assistant, you will fill in the six TODOs of `time_server.c`:

```console
make
./time_server
```

and connect to it from a second terminal, then look at its sockets:

```console
nc localhost 5000
ss -tlnp
```

Then you will connect a second client while the first one is connected, and look at the two connections with `ss -tn`.
You will also take `htons()` out of TODO 3 and look for the port in `ss -tln`, and you will stop and restart the server while a client is connected, with and without TODO 2.

The question to think about afterwards: while the server was busy with the first client, who accepted the connection of the second one, and where did its line wait?
