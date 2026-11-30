# Demo: A Request and a Reply, through Pipes

A parent and its child exchange two messages through two pipes: the child asks, the parent answers.

## Goal

See how related processes come to share a pipe, why a conversation needs two pipes, and which ends each process keeps.

## Background

`pipe()` creates a pipe and returns two file descriptors in an array: `fds[0]` is the read end and `fds[1]` is the write end.
What is written to the write end can be read from the read end, in order and once.

A pipe has no name.
The process that called `pipe()` has both ends, and a process created afterwards with `fork()` has them too, because it starts with a copy of the descriptor table.
That is the only way a second process gets hold of a pipe.

A pipe carries data one way.
For a request and a reply the program makes two: `to_server` and `from_server`.

| Process | Role | Keeps | Closes |
| --- | --- | --- | --- |
| child | client | write end of `to_server`, read end of `from_server` | the other two |
| parent | server | read end of `to_server`, write end of `from_server` | the other two |

The client sends `gogogo`; the server sends it back in capitals.

## Build and run

```console
make
./client_server
```

## Results and explanations

```text
$ ./client_server
pipe() = read end 3, write end 4: to the server
pipe() = read end 5, write end 6: from the server
[server 779111] read(3)  = 7: gogogo
[server 779111] write(6) = 7: GOGOGO
[client 779121] write(4) = 7: gogogo
[client 779121] read(5)  = 7: GOGOGO
```

The two calls to `pipe()` took the four lowest free entries, 3 to 6.
Both pipes exist before `fork()`, so the child's table has the same four entries, leading to the same two pipes.

Seven bytes went each way: the six letters and the `\0` that ends the string.

The lines of the two processes can come out in another order, since each process prints after its call has returned and they run at the same time.
The order of the calls themselves is fixed by the pipes: the server's `read(3)` cannot return before the client's `write(4)`, and the client's `read(5)` cannot return before the server's `write(6)`.
Nothing in the program makes one process wait for the other; `read()` on an empty pipe does it.

Why two pipes?
With one, both processes would read and write the same buffer.
The client would write its request and then call `read()` for the reply, and could get its own request back, before the server ever saw it.

Each process closes two of its four descriptors at once.
It is not needed for this exchange to work, and it is a habit to have: the [pipe-ends demo](../pipe-ends) shows what a forgotten write end does.

## Going further

* Make the server answer three requests in a loop, and the client send three.
  How does the server know when to stop, without counting?
* Remove the two `close()` calls at the beginning of `server()`, and make the server read until `read()` returns 0.
  What happens when the client is done?
* Use one pipe for both directions and run the program a few times.
  What does the client receive?
* Replace the two pipes with one `socketpair(AF_UNIX, SOCK_STREAM, 0, fds)`.
  Which descriptors does each process keep now?

## References

* `man 2 pipe`, `man 7 pipe`
* `man 2 socketpair`
* Kerrisk, *The Linux Programming Interface*, sections 44.1 to 44.3
