# Demo: A Request and a Reply, through a Unix Socket

The exchange of lecture 10's pipe and FIFO demos, through one pair of sockets.
Two terminals, in this directory.

## Run

```console
make
./server            # first terminal
ls -l socket_channel
./client            # second terminal, twice
```

Then stop the server with `Ctrl+C` and run `./client` once more.

## Ask

* Where does the server stop before the client is started?
* What does `ls -l` show for the socket, and what size?
* On which descriptor does the server receive the request?
  Which call returned it?
* How many descriptors does the client use, where the FIFO client used two?
* What does the client get when no server is running?
