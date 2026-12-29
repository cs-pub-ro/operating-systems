# Going Further: An Echo Server for Several Clients

With answers.

## Things to try

1. **Remove `pthread_detach()`**, connect and disconnect 100 clients one after the other, and look at `VmSize` in `/proc/<pid>/status`.

   On one run, 888 MB without `pthread_detach()` and 76 MB with it, from 2.5 MB at the start.
   A thread that ends and is neither joined nor detached keeps its stack, 8 MiB by default, until someone joins it.
   `ls /proc/<pid>/task` lists only the threads that run, so it does not show them.
1. **Run out of descriptors**: start the server with a limit of 12, `(ulimit -n 12; ./echo_threads > /dev/null)`, and connect a dozen clients that stay connected.

   `accept()` fails with `EMFILE` and the connection stays in the queue, so the next `accept()` fails at once too.
   The server prints `accept: Too many open files` without end: over a million lines in one second, at 82% of a processor, on one run.
   A real server waits a little after such an error, or keeps a spare descriptor that it closes to accept the connection and close it.
1. **A pool of threads**: create 4 threads at startup, each running a loop of `accept()` and `serve()` on the same listening socket.

   It works: the kernel gives each connection to one of the threads that wait in `accept()`.
   The threads are created once, and the server never has more than 4 of them; a fifth client waits until one of the four leaves.
   Lecture 11, part 05, *A pool of workers*, compares the two designs.
1. **Count with a mutex** instead of `_Atomic`.

   A `pthread_mutex_t` around `echoed += n`, and around the read in `check_report()`.
   The result is the same.
   `_Atomic` makes the addition one instruction that the processor does indivisibly, which is cheaper than a lock and enough for one variable.

## Questions to answer

* Why do `send_all()` and `serve()` need no lock?

  **Answer:** Everything they use is their own: the arguments, the buffer on the stack of the thread, and a socket that no other thread uses.
  Only `echoed` is shared.

* Two clients send at the same time, and both threads print what they receive.
  Can the bytes of the two clients mix in the output?

  **Answer:** Block by block, yes; inside a block, no.
  `fwrite()` locks the `FILE` for the length of the call, so a block of one client is written whole, but the blocks of the two clients alternate in the order in which the threads got to `fwrite()`.

* A client leaves.
  How long does its thread take to notice, here and in the second demo?

  **Answer:** Here, at once: the thread waits in `recv()`, which returns 0 when the client closes.
  In the second demo, up to two seconds: that thread only sends, and the first `send()` after the client has left still succeeds; the second one fails.

* `SIGUSR1` is sent to the process.
  Which thread runs the handler?

  **Answer:** Any thread that does not block the signal; the kernel picks one.
  That thread's call fails with `EINTR` and it prints the report.

## Discussion points

* **A thread for each connection is simple.**
  Each client costs a thread and a stack, and a thousand idle clients cost a thousand threads.
* **Whatever is tied to a connection is released on every path out of it**: the memory, the socket, the thread.

## References

* `man 3 pthread_create`, `man 3 pthread_detach`
* `man 2 accept`: `EMFILE`
* `man 2 getrlimit`: `RLIMIT_NOFILE`; `help ulimit` in `bash`
* Lecture 11, part 05: *Multiple Clients*
