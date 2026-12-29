# Demo 02: The Time for Several Clients

**Tools:** GCC, Make, nc

**Directory**: `demo-02-time-threads/`

## Goal

Reference implementation of a server that sends the time to each client once a second, until the client leaves, with a thread for each connection.
It shows the three things every threaded server gets right or wrong: how each thread gets its socket, what happens to the process when a client leaves, and who releases the thread.

## Background

The main thread runs the loop around `accept()`.
For each connection, it starts a thread that serves the client, and goes back to `accept()` at once.

```c
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
		   void *(*start)(void *), void *arg);
int pthread_detach(pthread_t thread);
```

The thread function gets one `void *` argument, and here it has to be the socket.

Files:

* `time_threads.c` - the solution.
* `test.sh` - three clients at once, a line a second for each, four threads while they are connected, one thread and one socket after they leave, and three connections accepted in a row, each served by its own thread.

## Build & Run

```console
make
./time_threads
```

With two clients, the second one connected a second after the first:

```text
2026-12-28 22:40:33
2026-12-28 22:40:34
2026-12-28 22:40:35
2026-12-28 22:40:36
```

```text
2026-12-28 22:40:34
2026-12-28 22:40:35
2026-12-28 22:40:36
```

The server has three threads while they are connected.

## Results and Explanations

### TODO 1: the argument of the thread

```C
arg = malloc(sizeof(*arg));
if (arg == NULL) {
	perror("malloc");
	close(fd);
	continue;
}
*arg = fd;
```

The address of `fd` would do, if the thread read it at once.
It does not: the new thread runs when the scheduler lets it, and by then the main thread may have accepted the next connection into the same `fd`.
Two threads then serve the same socket, and one socket has no thread.

The race is rare when connections come one at a time.
It shows when several connections wait in the queue: stop the server with `kill -STOP`, connect three clients, and resume it with `kill -CONT`.
With `&fd`, the threads served the sockets 5, 6 and 6 on one run, and 6, 6 and 6 on another.
The client of socket 4 got nothing, and the client of socket 6 got two or three lines a second.

### TODO 2: the thread

```C
rc = pthread_create(&thread, NULL, serve, arg);
if (rc != 0) {
	fprintf(stderr, "pthread_create: %s\n", strerror(rc));
	free(arg);
	close(fd);
	continue;
}
```

`pthread_create()` returns the error number, and does not set `errno`, so `perror()` would print the wrong message.

### TODO 3: `pthread_detach()`

A thread that ends keeps its stack and its return value until another thread calls `pthread_join()` for it.
Nobody does here, so the thread is detached, and everything it had is released when it ends.
Without it, each client that has come and gone leaves 8 MiB of stack mapped in the server.

### TODO 4: `free()`

The thread copies the number into a local variable and frees the memory, which nobody else will.

### TODO 5: `MSG_NOSIGNAL`

```C
if (send(fd, line, len, MSG_NOSIGNAL) < 0) {
```

A `send()` on a connection that the client has closed raises `SIGPIPE`, as a `write()` to a pipe with no reader does in session 10.
The signal is for the process, and it ends the process, with all its threads: every other client loses its connection.
Without the flag, the server ended with status 141, 128 + 13, when one client left, and the other client got end of file.
With it, `send()` fails with `EPIPE`, and only the thread of that client ends:

```text
[thread] socket 4: Broken pipe
```

The thread notices a second or two after the client left.
`strace -f -e trace=sendto` shows why: the first `send()` after the client has closed returns 20, as if nothing had happened, because the kernel cannot know yet that nobody will read.
The client's kernel answers with a reset, and the next `send()` fails.

## References

* `man 3 pthread_create`, `man 3 pthread_detach`
* `man 2 send`: `MSG_NOSIGNAL`, `EPIPE`
* `man 7 signal`: `SIGPIPE`
* Lecture 11, part 05: *A flow of execution for each client*
