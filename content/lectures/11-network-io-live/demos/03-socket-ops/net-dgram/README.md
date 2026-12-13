# Demo: A Request and a Reply, through a Datagram Network Socket

The same exchange with no connection.
Two terminals, in this directory.

## Run

```console
make
./server            # first terminal
./client            # second terminal, twice
```

Then stop the server with `Ctrl+C` and run `./client` once more.

## Ask

* Which of the calls of a connection are missing, in the server and in the client?
* How many sockets does the server have after two clients?
* How does the server know where to send each reply?
* With no server, what did `sendto()` return?
  What does the client know after two seconds?
