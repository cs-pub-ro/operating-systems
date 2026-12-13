# Session 11: Network I/O - Full Contents

## 0. Pitch

- **demo**: `lsof -p $(pidof Discord | head -1) -a -d 0-1023`: show how many are sockets, FIFOs and pipes
- **demo**: start a simple server that keeps connections alive; connect 1, 2, 3, .. clients, show how each client has a new file descriptor (the socket) and that there are N+1 file descriptors on the server (listening / server socket and connection sockets)

## 1. Reminder: Sockets vs Pipes

- types of IPCs
- 2 endpoints for a connection: each belonging to another process
- single buffer (pipes - one buffer for both endpoints) vs 4 buffers (sockets - 2 buffers for each endpoint)
- identifying the channel to "attach" to:
  - pipes: inherited (related processes)
  - FIFO: filesystem entry
  - UNIX socket: filesystem entry (created by server)
  - network socket: source IP address, destination IP address, source port, destination port
- like any IPC, sockets connect processes
- when doing communication, one process is the server, and others are clients
- generally we say: a server waits for connections, clients connect to the server
- each socket is a file descriptor in the file description table of a process
- **diagram**: file descriptor -> socket structure (socket information / identification + pointers to buffers)
- **demo**: each socket creation operation creates a new entry in the file descriptor table

## 2. Types of Sockets

- UNIX / local domain sockets: local processes connected together
  - fast transfer
  - file entry for a socket
  - the file is the "connection point"
- network / Berkeley sockets: processes run on different hosts
  - speed depends on network device, geography, network load
  - connection point is a network address: IP address and port
  - local communication can still happen via loopback interfaces / localhost
  - communication passes through a networking stack, a bit slower than local domain sockets
- a channel is created between two sockets (client socket and server socket)
- **diagram**: local vs network sockets

## 3. Socket Operations

- one socket is a server, the other(s) are clients
- **diagram**: the client-server model (asymmetry: one server, multiple clients)
- **diagram**: typical sequence:
   - S: create server socket
   - S: wait for connections
   - C: initiate connection
   - S: create connection
   - S-C: communicate
   - C: close connection
- connection-oriented (stream) (TCP) vs datagram (UDP)
- for TCP: a separate connection socket is created per each client
  - for N clients: 1 server socket, N connection sockets
- for UDP: no actual connection; the server socket receives all datagrams for all clients
  - for N clients: 1 socket
- **demo**: connections to a UNIX, a net-stream (TCP) and a net-datagram (UDP) server

## 4. Socket Buffer Internals

- each socket has two buffers, implemented as ring buffers
- calls are send() / recv(), or read() / write()
  - they are basically memcpy() calls between kernel space and user space
  - they use synchronization behind the scenes when the buffer is full (at send()) or it's empty (at write())
- when send buffer buffer is full, at send(), the sender blocks
- when receive buffer is empty, at recv(), the receiver blocks
- sender either:
  - returns number of bytes available to send
  - blocks until at least a slot is available in the buffer
  - returns error
- receiver either:
  - returns number of bytes available to receive
  - blocks waiting for at least on byte is in the buffer
  - return 0 if connection is closed
  - returns error
- **demo**: have a client send data on a local UNIX socket, until it blocks (the server doesn't read data)

## 5. Multiple Client Connections

- C10k problem: https://www.kegel.com/c10k.html
- **diagram**: serve multiple clients (simultaneously)
- approaches:
  - naive: single process or single thread for each connection
  - actual: process pool (pre-fork) or thread / worker pool - capacity size of pool could be expanded live, in a limit
  - advanced: async I/O (potentially combined with thread pool) - out of scope for this lecture
- **demo**: worker pool for serving multiple client requests that reply with the message that was sent (and keep the connection open for each client connection, until client closes the connection)

## Conclusion and Takeaways

- Sockets are a bidirectional IPC mechanism, connecting two processes together.
- In socket communication, a process acts as a single receiver (server) and other processes act as senders (clients).
- Network sockets are the only IPC to allow communication between processes on different systems.
- Socket operations have a sequence of step to establish a communication channel.
- Socket operations (like all I/O operations) are blocking.
  Blocking happens when send buffer is full (for send operations) or when receive buffer is empty (for receive operations).
- For a server to handle multiple client connection it has to have multiple execution flows, either via process / thread pools, or via asynchronous operations.
