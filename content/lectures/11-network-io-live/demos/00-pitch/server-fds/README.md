# Demo: One Port, Many Connections

The server listens on port 4242, greets each client and keeps the connection open.
Four terminals: one for the server, three for the clients.

## Run

```console
make
./server                              # first terminal
nc localhost 4242                     # second, third and fourth terminal
lsof -p <PID of server> -a -d 0-1023  # any terminal
```

## Ask

* The server called `socket()` once.
  How many sockets does it have with three clients connected?
* Which descriptor has no client on it, and what is its state?
* All three clients connected to port 4242. What is different between the three connections?
* Where did descriptors 4, 5 and 6 come from?
