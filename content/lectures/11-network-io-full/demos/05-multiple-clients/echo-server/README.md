# Demo: An Echo Server, Four Ways

A server that sends back what it receives, and that can serve its clients one at a time, with a process each, with a thread each, or with a pool of four threads.

## Goal

See that a server which waits in `recv()` for one client cannot serve another, and compare three ways of giving it more than one flow of execution.

## Background

`./server <mode>` listens on port 4242.
For each message it receives it sleeps 100 ms and sends the message back, until the client closes the connection.
The sleep stands for the work a real server does for a request: a computation, a query, a file read.

| Mode | Who serves a connection |
| --- | --- |
| `serial` | the main thread, which does not call `accept()` again until the client has left |
| `processes` | a child process, created with `fork()` when the connection is accepted |
| `threads` | a thread, created with `pthread_create()` when the connection is accepted |
| `pool` | one of four threads created at the start, which take connections from a queue |

The queue of the pool is an array of descriptors used as a ring buffer, with a mutex and two condition variables.
The main thread puts each accepted socket in it, and a worker with nothing to do sleeps until one arrives.

`./clients [N]` starts N threads, 20 by default.
Each connects, sends one message, waits for it to come back and closes.
The program prints how long it took until all were answered.

## Build and run

By hand first, with three terminals:

```console
make
./server serial        # first terminal
nc localhost 4242      # second terminal: type a line, and leave it connected
nc localhost 4242      # third terminal: type a line
```

Then with many clients, for each mode:

```console
./server serial        # first terminal
./clients              # second terminal
./clients 100
```

Stop the server with `Ctrl+C` between modes.

## Results and explanations

### By hand

With `./server serial`, the first `nc` gets its line back after 100 ms.
The second `nc` connects, sends its line and gets nothing.
When the first is stopped with `Ctrl+C`, the answer to the second appears.

```text
$ ./server serial
[server] PID 457477, mode "serial", listening on port 4242
[main] serving descriptor 4
[main] descriptor 4: the client is gone
[main] serving descriptor 4
```

The main thread was inside `recv()` on the first client's socket, waiting for a second line that did not come.
The second client was connected the whole time: the kernel had completed its connection and kept it in the queue of the listening socket, and its line was in a receive buffer.
Nobody had called `accept()` for it.

With `./server threads` or `./server pool`, both clients are answered.

### With many clients

```text
$ ./server serial
$ ./clients
20 clients, one message each: all answered after 2.01 s
the client that waited longest waited 2.00 s
```

```text
$ ./server threads
[server] PID 456985, mode "threads", listening on port 4242
[thread 1] serving descriptor 4
[thread 2] serving descriptor 5
[thread 3] serving descriptor 6
[thread 4] serving descriptor 7
$ ./clients
20 clients, one message each: all answered after 0.10 s
the client that waited longest waited 0.10 s
```

```text
$ ./server pool
[server] PID 457230, mode "pool", listening on port 4242
[server] 4 workers wait for connections
[worker 1] serving descriptor 4
[worker 4] serving descriptor 7
[worker 3] serving descriptor 5
[worker 2] serving descriptor 6
[worker 1] descriptor 4: the client is gone
[worker 3] descriptor 5: the client is gone
[worker 1] serving descriptor 8
$ ./clients
20 clients, one message each: all answered after 0.50 s
the client that waited longest waited 0.50 s
```

| `./server` | 20 clients | 100 clients | Flows of execution |
| --- | ---: | ---: | --- |
| `serial` | 2.01 s | 10.03 s | 1 |
| `processes` | 0.10 s | 0.12 s | one process for each connection |
| `threads` | 0.10 s | 0.12 s | one thread for each connection |
| `pool` | 0.50 s | 2.51 s | 4 threads, always |

**`serial` serves the requests one after the other**: 20 requests of 100 ms take 2 seconds, and the last client waits for the other 19.

**`processes` and `threads` serve all of them at the same time.**
Twenty clients are twenty flows of execution, and all are answered after the time of one request.
In `processes` mode every child reports descriptor 4, because each has its own descriptor table and the parent closes its copy after `fork()`; in `threads` mode the descriptors are 4, 5, 6 and so on, in one shared table.

**`pool` serves four at a time**: 20 clients are 5 rounds of 100 ms.
It is slower than a thread for each connection in this test, and it has a limit that the other two do not have: under any load the server has four threads, and the clients that do not fit wait in the queue.
The descriptors go up to 8 and beyond while only four are being served, because the main thread accepts connections faster than the workers finish.

## Going further

* Run `./clients 1000` against `./server threads`, and watch the number of threads with `ls /proc/<PID>/task | wc -l` in a loop.
  Then against `./server pool`.
* Change `POOL_SIZE` to 20 and run `./clients` and `./clients 100` again.
  What size would you choose for a server with this kind of request, and what would you need to know to choose?
* Replace the `usleep()` with a loop that computes for 100 ms.
  Run `./clients 100` against the `threads` mode again.
  What limits the server now, and how many workers are worth having?
* In `processes` mode, connect a client with `nc`, then stop the main process from another terminal with `kill <PID>`, and run `pgrep -a server`.
  Who still serves the client, and who is its parent now?
  Why does `Ctrl+C` in the server's terminal not leave anything behind?
* In `pool` mode the queue has 16 places.
  What does the main thread do when it is full, and what happens to the clients that connect meanwhile? Find the `128` in the source.
* Read `man 2 poll` and sketch a fifth mode: one thread that serves every client.

## References

* Dan Kegel, [The C10K problem](https://www.kegel.com/c10k.html)
* `man 2 accept`, `man 2 listen`, under the backlog
* `man 3 pthread_create`, `man 3 pthread_cond_wait`
* Kerrisk, *The Linux Programming Interface*, chapter 60 (sockets: server design)
* Stevens, Fenner and Rudoff, *UNIX Network Programming, Volume 1*, chapter 30 (client and server design alternatives)
