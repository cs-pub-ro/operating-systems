# Demo: A Request and a Reply, through FIFOs

The exchange of the [pipe demo](../pipe), between two programs that are started separately.

## Goal

See that a FIFO is a pipe that a process finds by name, so that two processes with no common ancestor to prepare them can talk.

## Background

A **FIFO**, or named pipe, is a pipe with a path in the file system.
`mkfifo()` creates the path; `open()` on the path gives a descriptor for one end, the read end with `O_RDONLY` and the write end with `O_WRONLY`.
After that it is a pipe: one buffer, one direction, `read()` and `write()`.

A request and a reply need two, as with pipes.

| Program | What it does |
| --- | --- |
| `server` | creates `to_server.fifo` and `from_server.fifo`, reads a request from the first, writes the reply to the second |
| `client` | opens both, writes a request to the first, reads the reply from the second |

The two names are in `fifo.h`, which both programs include.
That header is all they have in common.

## Build and run

Two terminals, in this directory.

```console
make
./server            # first terminal; it waits
ls -l *.fifo        # second terminal
./client            # second terminal
```

## Results and explanations

The first terminal, before the client is started:

```text
$ ./server
[server] mkfifo("to_server.fifo") done
[server] mkfifo("from_server.fifo") done
[server] open("to_server.fifo", O_RDONLY) ...
```

The second terminal:

```text
$ ls -l *.fifo
prw-r--r-- 1 student student 0 Nov 29 12:05 from_server.fifo
prw-r--r-- 1 student student 0 Nov 29 12:05 to_server.fifo
$ ./client
[client] open("to_server.fifo", O_WRONLY) = 3
[client] write(3) = 7: gogogo
[client] open("from_server.fifo", O_RDONLY) = 4
[client] read(4)  = 7: GOGOGO
```

And the first terminal goes on:

```text
[server] open("to_server.fifo", O_RDONLY) = 3
[server] read(3)  = 7: gogogo
[server] open("from_server.fifo", O_WRONLY) = 4
[server] write(4) = 7: GOGOGO
```

`ls -l` shows a `p` where a file has a `-`, and a size of 0.
The size stays 0 whatever goes through: the path names a meeting point, and the data is in a buffer in the kernel, as for any pipe.

The server stops at its first `open()`.
A FIFO opened for reading waits for somebody to open it for writing, and the other way around.
The client's `open(O_WRONLY)` is that somebody, and both calls return together.
The same happens for the second FIFO, with the roles swapped.

From there on the calls are those of the pipe demo, with the same result.

| | Pipe | FIFO |
| --- | --- | --- |
| created with | `pipe()` | `mkfifo()` |
| a process gets an end | from `pipe()`, or by inheritance | with `open()`, by name |
| who can be at the other end | a relative | any process that may open the path |
| `open()` | does not exist | waits for the other end |
| after the program ends | gone with its last descriptor | the path stays, until `unlink()` |
| buffer, direction, `read()`, `write()` | one, one way | the same |

The order of the opens matters.
Each program opens `to_server.fifo` first and `from_server.fifo` second.
If the client opened them the other way around, it would wait for a writer on `from_server.fifo` while the server waited for a writer on `to_server.fifo`: each waiting for what the other does next.
That is the deadlock of lecture 08, made of two `open()` calls.

## Going further

* Start the client first, with no server and no FIFOs.
  Then run `make clean`, start the server, stop it with `Ctrl+C`, and start the client alone.
  Explain both outcomes.
* Swap the two `open()` calls in `client.c` and run the pair.
  Look at both processes with `ps -o pid,stat,wchan:20,cmd -C server,client`.
* Be the client yourself: with the server waiting, run `echo hello > to_server.fifo` and then `cat from_server.fifo`.
* Start the server and two clients.
  What does the second client do, and why?
* Why does the server not delete the FIFOs when it is done? What would a second client, started a moment later, find?

## References

* `man 7 fifo`, `man 3 mkfifo`, `man 1 mkfifo`
* Kerrisk, *The Linux Programming Interface*, sections 44.7 and 44.8
