# Exercise 02: An Echo Server for Several Clients

**Tools:** GCC, Make, nc, cmp

**Directory**: `02-echo-threads/`

## Goal

Make the echo server of exercise 01 serve several clients at the same time, with a thread for each connection, as in the second demo.
After this exercise you will be able to write a threaded server that leaves nothing behind when its clients leave.

## Background

`send_all()` and `serve()` work in a thread as they are: each thread has its own socket and its own buffer, on its own stack.
Two things change.

* **What the threads share.**
  `echoed` is one variable, and every thread adds to it.
  `echoed += n` reads the value, adds, and writes it back, and two threads that do it at the same time can lose an addition.
* **What each thread holds.**
  A server runs for months.
  A thread that does not close its socket leaves a descriptor open for each client, and after about a thousand clients `accept()` fails with `EMFILE`, *too many open files* (`ulimit -n` gives the limit).
  A thread that is never joined keeps its stack, unless it is detached.

## Your Task

Open `echo_threads.c` and complete the four TODOs.

1. **Copy `send_all()` and `serve()`** from your `01-echo-server/echo_server.c`.
1. **Make `echoed` safe** to update from several threads.
1. **Release what the thread holds**, in `connection()`: the memory of its argument, and the socket.
1. **Start a thread** for each connection, and detach it.

## Build & Run

```console
make
./echo_threads > /dev/null
```

and, in two other terminals:

```console
nc localhost 5000
```

## Check Your Work

* Two `nc` clients, connected at the same time, both get their echo at once.
* Count the threads while three clients are connected, and after they leave: `ls /proc/$(pgrep echo_threads)/task | wc -l`.
* List the descriptors after the clients leave: `ls -l /proc/$(pgrep echo_threads)/fd`.
  Only 0, 1, 2 and the listening socket should be left.
* Twenty clients at once, each with a binary file, all come back intact:

  ```console
  for i in $(seq 20); do nc -N localhost 5000 < /usr/bin/ls | cmp - /usr/bin/ls & done; wait
  ```

  Then `kill -USR1 $(pgrep echo_threads)`: the report should be twenty times the size of `/usr/bin/ls`, plus anything else you sent.
* Discuss with the teaching assistant: a client that connects and sends nothing costs this server a thread.
  What does it cost the server of exercise 01?
