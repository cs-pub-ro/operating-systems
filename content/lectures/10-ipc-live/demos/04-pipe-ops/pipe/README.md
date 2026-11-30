# Demo: A Request and a Reply, through Pipes

A child sends `gogogo` to its parent, and the parent sends it back in capitals.
Two pipes, both created before `fork()`.

## Run

```console
make
./client_server
```

## Ask

* Why are the four descriptors 3, 4, 5 and 6?
* How does the child come to have them?
* Which two does each process keep, and which two does it close?
* Why two pipes? What could the client read if there were one?
