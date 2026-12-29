# Going Further: An Echo Server for Several Clients

Optional.

## Things to try

1. **Remove `pthread_detach()`**, connect and disconnect 100 clients one after the other, and look at `VmSize` in `/proc/<pid>/status`.
1. **Run out of descriptors**: start the server with a limit of 12, `(ulimit -n 12; ./echo_threads > /dev/null)`, and connect a dozen clients that stay connected.
1. **A pool of threads**: create 4 threads at startup, each running a loop of `accept()` and `serve()` on the same listening socket.
1. **Count with a mutex** instead of `_Atomic`.

## Questions to answer

* Why do `send_all()` and `serve()` need no lock?
* Two clients send at the same time, and both threads print what they receive.
  Can the bytes of the two clients mix in the output?
* A client leaves.
  How long does its thread take to notice, here and in the second demo?
* `SIGUSR1` is sent to the process.
  Which thread runs the handler?

## Discussion points

* **A thread for each connection is simple.**
  Each client costs a thread and a stack, and a thousand idle clients cost a thousand threads.
* **Whatever is tied to a connection is released on every path out of it**: the memory, the socket, the thread.

## References

* `man 3 pthread_create`, `man 3 pthread_detach`
* `man 2 accept`: `EMFILE`
* `man 2 getrlimit`: `RLIMIT_NOFILE`; `help ulimit` in `bash`
* Lecture 11, part 05: *Multiple Clients*
