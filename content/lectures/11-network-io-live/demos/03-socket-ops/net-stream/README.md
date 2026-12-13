# Demo: A Request and a Reply, through a Stream Network Socket

The Unix socket demo with network sockets: the address is a port.
Two terminals, in this directory.

## Run

```console
make
./server                    # first terminal
./client                    # second terminal, twice
diff ../unix/server.c server.c
```

From another machine on the same network: `./client <IP address of the server's machine>`.

## Ask

* Which calls differ from those of the Unix socket demo?
* The client did not call `bind()`.
  Which port does its end of the connection have, and who chose it?
* How did the server learn the address of the client?
* Why does the second client get descriptor 4 again?
