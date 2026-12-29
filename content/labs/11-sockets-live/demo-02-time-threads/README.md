# Demo 02: The Time for Several Clients

**Directory**: `demo-02-time-threads/`

In the first demo, a client waited until the one before it left.
This server sends the time once a second, for as long as the client stays connected, so each connection needs a flow of execution of its own.
Here it is a thread: the main thread accepts the connections, and each connection gets a new thread that serves it.

With the teaching assistant, you will fill in the five TODOs of `time_threads.c`.
As given, the program serves each client in the main thread:

```console
make
./time_threads
```

with a client in each of two other terminals:

```console
nc localhost 5000
```

Before TODO 5, you will end a client with Ctrl+C, look at what happens to the server, and run `echo $?` in its terminal.
After it, you will count the threads of the server while clients come and go:

```console
ls /proc/$(pgrep time_threads)/task
```

The question to think about afterwards: why does each thread get its socket number in memory of its own, from `malloc()`, and not the address of `fd` in `main()`?
