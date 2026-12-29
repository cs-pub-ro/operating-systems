# Instructor Notes: An Echo Server for Several Clients

## Purpose

The second demo applied to the student's own server, with the two things the demo did not stress: a variable that the threads share, and the resources of a thread that ends.
It is short on purpose; groups that are late can do it in ten minutes.

## Expected answers

* **TODO 1**: `send_all()` and `serve()` pasted from exercise 01.
* **TODO 2**: `_Atomic` on `echoed`, or a mutex around the addition and the read.
* **TODO 3**: `free(arg)` after the copy, `close(fd)` after `serve()`.
* **TODO 4**: `pthread_create()` with `connection`, the error path, `pthread_detach()`.

## Things students get wrong

* **No `close()` in the thread**: everything works, and `/proc/<pid>/fd` fills with sockets.
  The check that lists the descriptors is the one that shows it.
* **`pthread_join()` right after `pthread_create()`**: the server is serial again.
* **`&fd` as the argument**, carried over from a demo they did not finish.
* **`echoed` left as it is**: no check fails; ask what `+=` is made of.

## Verified reference values

| Fact | Value |
| --- | --- |
| Ten clients connected together | 11 threads; all ten answered |
| Twenty clients with 1 MiB each, at once | all intact; 20,971,611 bytes echoed in the test, as `SIGUSR1` reports |
| After the clients leave | 1 thread, descriptors 0 to 3 |
| Without `close()` in the thread | 31 sockets left after the test's 30 clients |
| With `&fd` | on one run, 7 of 10 clients answered, 27 bytes missing from the output |
| Without `pthread_detach()`, 100 clients one after the other | `VmSize` 888 MB, against 76 MB with it |
| `ulimit -n 12` and a dozen clients | `accept: Too many open files` over a million times a second, at 82% of a processor |
| `make test` | six checks, `PASSED` |

## Practical notes

* The server prints what it echoes, from every thread; run it with `> /dev/null` for the checks with files.
* `for ... & done; wait` in the check starts twenty `nc` at once; on a slow VM a few seconds pass before `wait` returns.
