# Exercise 02: An Echo Server for Several Clients

**Tools:** GCC, Make, nc, cmp

**Directory**: `02-echo-threads/`

## Goal

Reference implementation of the echo server of exercise 01 with a thread for each connection.
The functions that talk to the client are unchanged; what changes is what the threads share and what each one has to release.

## Background

A thread for each connection, as in the second demo: the main thread accepts, each thread serves one client and ends when the client leaves.

`send_all()` and `serve()` use only their arguments, a buffer on the stack of the thread, and their own socket, so they work in a thread as they are.
The one thing the threads share is the counter of bytes echoed.

Files:

* `echo_threads.c` - the solution.
* `test.sh` - ten clients connected together and each answered while the others wait; twenty clients at once with 1 MiB each, all of it back intact; the count of bytes printed and reported; one thread and one socket left at the end.

## Build & Run

```console
make
./echo_threads > /dev/null
```

```console
for i in $(seq 20); do nc -N localhost 5000 < /usr/bin/ls | cmp - /usr/bin/ls & done; wait
```

prints nothing: all twenty copies came back intact.

## Results and Explanations

### TODO 1: `send_all()` and `serve()`

Copied from exercise 01, unchanged.

### TODO 2: the counter

```C
static _Atomic unsigned long long echoed;
```

`echoed += n` on an ordinary variable is a load, an addition and a store, and two threads that do it at the same time can both load the same value: one addition is lost.
On an `_Atomic` variable, the compiler makes `+=` one indivisible instruction: `lock xadd` in this build, on x86.
A mutex around the addition works too.

The test sends 20 MiB from twenty clients at once, and the report of `SIGUSR1` is checked against the sum.
The lost addition is rare, and the test does not catch it; the reason for `_Atomic` is that the program is wrong without it, not that a test fails.

### TODO 3: what the thread releases

```C
int fd = *(int *)arg;

free(arg);

fprintf(stderr, "[server] client on socket %d\n", fd);
serve(fd);
close(fd);
```

Without the `close()`, each client that has come and gone leaves a socket open in the server.
The test counts the sockets of the server after its clients leave; without the `close()`, there were 31 of them where there should be one.
At about a thousand, the limit of `ulimit -n`, `accept()` fails with `EMFILE`.

### TODO 4: the thread

```C
rc = pthread_create(&thread, NULL, connection, arg);
if (rc != 0) {
	fprintf(stderr, "pthread_create: %s\n", strerror(rc));
	free(arg);
	close(fd);
	continue;
}

pthread_detach(thread);
```

As in the second demo.
With ten clients connected, the server has eleven threads.
After they leave, one, and one socket, the listening one: `ls -l /proc/$(pgrep echo_threads)/fd` shows 0, 1, 2 and 3.

Passing `&fd` instead of a copy fails the test: on one run, seven of ten clients connected together were answered, and 27 bytes were missing from the output.

## References

* `man 3 pthread_create`, `man 3 pthread_detach`
* C11 `_Atomic`: [cppreference, atomic types](https://en.cppreference.com/w/c/language/atomic)
* `man 2 accept`: `EMFILE`
* Lecture 11, part 05: *A flow of execution for each client*
