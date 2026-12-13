# Demo: A Request and a Reply, through a Stream Network Socket

The exchange of the Unix socket demo, with network sockets: the server is found by an IP address and a port.

## Goal

See that the calls of a connection are the same for a network socket, that only the address changes, and that `accept()` tells the server the address of each client.

## Background

The server binds its socket to port 4242 on the address `0.0.0.0`, which stands for every address the machine has.
The client connects to `127.0.0.1`, this machine, unless another IP address is given as an argument.

The client does not call `bind()`.
When it connects, the kernel gives its socket a free port, and `getsockname()` returns it.

A stream network socket uses TCP, and tools print it as `TCP`.

## Build and run

Two terminals, in this directory.

```console
make
./server                 # first terminal
ss -ltnp 'sport = :4242'
./client                 # second terminal, twice
./client <IP address>    # from another machine, with the address of the server's machine
```

Stop the server with `Ctrl+C`.

## Results and explanations

```text
$ ./server
[server] socket(AF_INET, SOCK_STREAM) = 3
[server] bind(3, 0.0.0.0:4242) done
[server] listen(3) done
[server] accept(3) ...
[server] accept(3) = 4: a client at 127.0.0.1:41970
[server] recv(4) = 7: gogogo
[server] send(4) = 7: GOGOGO
[server] accept(3) ...
[server] accept(3) = 4: a client at 127.0.0.1:41982
[server] recv(4) = 7: gogogo
[server] send(4) = 7: GOGOGO
[server] accept(3) ...
```

```text
$ ./client
[client] socket(AF_INET, SOCK_STREAM) = 3
[client] connect(3, 127.0.0.1:4242) done, from 127.0.0.1:41970
[client] send(3) = 7: gogogo
[client] recv(3) = 7: GOGOGO
```

The lines are those of the Unix socket demo with the path replaced by `0.0.0.0:4242`.

**The client's port was chosen by the kernel**: 41970 the first time and 41982 the second.
The server did not know either in advance.
It learned them from `accept()`, which fills in the address of the client that connected.

**The listening socket is visible to the whole machine.**

```text
$ ss -ltnp 'sport = :4242'
State  Recv-Q Send-Q Local Address:Port Peer Address:Port Process
LISTEN 0      10           0.0.0.0:4242      0.0.0.0:*     users:(("server",pid=456527,fd=3))
```

The 10 under `Send-Q` is the second argument of `listen()`: how many connections may wait to be accepted.

**With no server, the client is refused**, as with the Unix socket.

```text
$ ./client
[client] socket(AF_INET, SOCK_STREAM) = 3
(client.c, 49): connect: Connection refused
```

## Going further

* Use `nc localhost 4242` as the client, and type a word.
  Then use `nc -l -p 4242` as the server and run `./client`.
  The programs on the two sides only have to agree on the bytes.
* Remove the `setsockopt(SO_REUSEADDR)` from the server, run it, serve one client, stop it and start it again at once.
  What fails, and for how long?
* Bind the server to `INADDR_LOOPBACK` in place of `INADDR_ANY`.
  Who can connect now?
* Run `strace -e trace=network ./client`, and match each line with a line of the source.
* The client sends 7 bytes and the server asks for up to 256.
  Is the server sure to get the 7 bytes in one `recv()`?
  The boundaries demo of part 04 has the answer.

## References

* `man 7 ip`, `man 7 tcp`
* `man 2 getsockname`, `man 3 inet_pton`
* `man 7 socket`, under `SO_REUSEADDR`
