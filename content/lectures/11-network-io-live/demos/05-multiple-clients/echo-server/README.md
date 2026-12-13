# Demo: An Echo Server, Four Ways

The server sends back what it receives, and takes 100 ms for each message.
`./server serial`, `./server processes`, `./server threads` or `./server pool` chooses who serves a connection.
`./clients` sends it 20 clients at the same time.

## Run

By hand, with three terminals:

```console
make
./server serial        # first terminal
nc localhost 4242      # second terminal: type a line, and stay connected
nc localhost 4242      # third terminal: type a line
```

Then, for each mode:

```console
./server serial        # first terminal
./clients              # second terminal
./clients 100
```

## Ask

* With the serial server, when does the second `nc` get its answer?
  Was it connected before that?
* How long do 20 clients take with the serial server, and why that long?
* With a thread for each connection, how many threads does the server have for 100 clients?
* The pool has four workers.
  How long will 20 clients take?
  And 100?
* Which of the modes still works with 50,000 clients?
