# Session 10: Inter-Process Communication - Full Contents

This is the complete version of the tenth lecture: the argument in full sentences, the diagrams, the demos with their reference output, and the reading behind each part.

Read it before the lecture if you want to follow the live delivery without taking notes, and after it for everything that was said once and quickly.
The one-page plan used during the lecture is [`10-ipc-live/`](../10-ipc-live).

Lecture 09 followed a byte from a process to the outside: a file descriptor, an entry in a table, a channel in the kernel, and behind the channel a file.
It sorted channels into two families and stayed with the first, the one that leads to data that stays.
This lecture takes the second: channels whose other end is a process.
It starts from one line of Python that runs another program and reads what it prints, and ends by doing what that line does, and what the shell does for `|` and `>`, with four system calls.

This is the second of the lectures on I/O.
Lecture 09 was the interface and the file; this one is communication between processes on one machine; lecture 11 is sockets and the network.

## Learning objectives

By the end of this lecture you should be able to:

* Tell a block channel from a stream channel, by how the data moves and by which operations make sense, and say which of the two a file, a disk, a terminal, a pipe and a socket are.
* Describe a ring buffer, and say what sending into a full one and receiving from an empty one do.
* Explain why two processes that talk through a file or through shared memory need a way to tell each other when the data is there, and what a channel between processes gives them instead.
* Describe an inter-process channel as two endpoints and a buffer kept by the kernel, with the operations send and receive.
* Tell a pipe from a socket by the number of buffers and the directions, and say how the second process finds the channel for a pipe, a FIFO, a Unix socket and a network socket.
* Exchange a request and a reply between two processes through pipes and through FIFOs.
* Predict what `read()` and `write()` do on a pipe that is empty, that is full, or that has lost its other end, and explain why a process closes the ends it does not use.
* Redirect the standard input or output of a process with `dup2()`, and explain how a shell implements `>` and `|` with `pipe()`, `fork()`, `dup2()` and `exec()`.

## What is here

| Part | What it answers | Demos |
| --- | --- | --- |
| [00. Pitch](#00-pitch-one-line-two-programs) | How does one program run another and read what it prints? | [`00-pitch/`](demos/00-pitch) |
| [01. Channels, where we left them](#01-channels-where-we-left-them) | What did lecture 09 establish, and what does it take for two processes to share a channel? | [`01-channels/`](demos/01-channels) |
| [02. Stream and block channels](#02-stream-and-block-channels) | How does the data move through a channel, and what is the buffer for? | [`02-stream-block/`](demos/02-stream-block) |
| [03. Inter-process channels](#03-inter-process-channels) | Why not talk through a file, or through memory? | [`03-inter-process-channels/`](demos/03-inter-process-channels) |
| [04. Pipes and buffers](#04-pipes-and-buffers) | One buffer or four, how the other end is found, and what happens when an end closes. | [`04-pipe-ops/`](demos/04-pipe-ops) |
| [05. Redirection](#05-redirection) | How do `>` and `\|` work, without the programs knowing? | [`05-redirect/`](demos/05-redirect) |
| [06. Conclusion](#06-conclusion) | What should survive the week? | -- |

The slides are in [`slides/`](slides); the demos, with build instructions and reference output, are in [`demos/`](demos).
The planned narrative of the live delivery is in [`STORYLINE.md`](STORYLINE.md), with [the storyline figure](media/00-pitch/storyline.svg) that walks through it.

## 00. Pitch: One Line, Two Programs

### A program that is mostly connections

Lecture 09 listed the channels of a shell and of a browser with `lsof`.
The [channels demo](demos/00-pitch/socket-pipe-fds) does it for a chat application, and looks at the `TYPE` column.

```text
$ lsof -p $(pidof -s Discord) -a -d 0-1023
COMMAND    PID    USER  FD      TYPE             DEVICE SIZE/OFF    NODE NAME
Discord 179400 student  0r       CHR                1,3      0t0       5 /dev/null
Discord 179400 student  1u      unix 0x0000000000000000      0t0    6038 type=STREAM (CONNECTED)
Discord 179400 student  2u      unix 0x0000000000000000      0t0    6039 type=STREAM (CONNECTED)
Discord 179400 student  3u   a_inode               0,16        0      70 [eventpoll:12]
Discord 179400 student  4u      unix 0x0000000000000000      0t0 1623176 type=SEQPACKET (CONNECTED)
Discord 179400 student  5r       REG                7,3 10467680     380 /snap/discord/262/usr/share/discord/icudtl.dat
[...]
Discord 179400 student 16r      FIFO               0,15      0t0 1600332 pipe
Discord 179400 student 17w      FIFO               0,15      0t0 1600332 pipe
[...]
```

Of its first 39 descriptors, 8 lead to regular files.
Nine are Unix sockets and four are ends of pipes: thirteen channels whose other end is a process.
Even its standard output and standard error, entries 1 and 2, are sockets.

A chat application is not unusual in this.
A browser runs every tab as a process, and the tabs talk to the main process; a desktop is dozens of processes that talk to a display server; a shell pipeline is processes in a row.
Programs are built out of processes, and processes that cannot talk are of no use to each other.

### One line of Python

The [Popen demo](demos/00-pitch/subprocess-popen) is a Python program of a dozen lines.
It does not search for anything: it runs `grep`, sends it three lines of text, and prints the ones `grep` sends back.

```python
with subprocess.Popen(["grep", "a"], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
    proc.stdin.write(b"gimme banners\n")
    proc.stdin.write(b"leave now\n")
    proc.stdin.write(b"never return\n")
```

```text
$ python3 run_grep_input.py
Three lines sent to grep. Press ENTER to continue ...
grep sent back: gimme banners
grep sent back: leave now
```

Two processes took part, and lecture 04 was firm about processes: each has its own address space, and neither can name a byte of the other.
The three lines left Python's memory and arrived in `grep`'s; two came back.
`grep` is the same program you run in a terminal: it reads its standard input and writes its standard output, and has no idea that Python is at both.

While the program waits for ENTER, `lsof` shows what is between them.

```text
$ lsof -p 779496 -a -d 0-1023
COMMAND    PID    USER   FD   TYPE DEVICE SIZE/OFF    NODE NAME
python3 779496 student    0u   CHR  136,1      0t0       4 /dev/pts/1
python3 779496 student    1u   CHR  136,1      0t0       4 /dev/pts/1
python3 779496 student    2u   CHR  136,1      0t0       4 /dev/pts/1
python3 779496 student    4w  FIFO   0,15      0t0 1886557 pipe
python3 779496 student    5r  FIFO   0,15      0t0 1886558 pipe
$ lsof -p 779498 -a -d 0-1023
COMMAND    PID    USER   FD   TYPE DEVICE SIZE/OFF    NODE NAME
grep    779498 student    0r  FIFO   0,15      0t0 1886557 pipe
grep    779498 student    1w  FIFO   0,15      0t0 1886558 pipe
grep    779498 student    2u   CHR  136,1      0t0       4 /dev/pts/1
```

Two pipes, and the `NODE` column says which is which.
Pipe 1886557 is open for writing in Python, as descriptor 4, and for reading in `grep`, as descriptor 0.
Pipe 1886558 goes the other way, from `grep`'s descriptor 1 to Python's descriptor 5.

![One line of Python, two processes, two pipes](media/00-pitch/popen.svg)

That raises the questions of the lecture.
What is a pipe, and where are the bytes while they are between the two processes?
How did `grep` come to have a pipe at entries 0 and 1, when it never asked for one?
And what did the one line of Python make the kernel do?

> **Takeaway.**
> Programs are made of processes, and processes are sealed off from one another.
> What passes between them passes through a channel that the kernel keeps, and one line of a library is enough to set one up: the lecture is about what that line does.

## 01. Channels, Where We Left Them

### A number, a table, a channel

Three things from lecture 09 carry the whole of this one.

A process reaches anything outside itself through an **I/O channel**, and it holds a channel as a **file descriptor**: a small integer, returned by the call that made the channel and passed to every call that uses it.

The descriptor is an index in the **file descriptor table** of the process, an array the kernel keeps, one per process.

```c
struct io_channel *fdt[1024];
```

An entry is empty, or points to a structure in the kernel that describes a channel.
The process holds the number and never sees the structure.

Three rules about the table were shown, and each is used today.

* A new channel gets the **lowest free entry**.
* **`fork()` copies the table**: the child starts with entries that point to the parent's channels.
* **Several entries can point to one channel**, in one table or in several, and the channel is freed when the last of them is closed.

### Two tables, one channel

Put the second and third rule together.
If entries in the tables of two processes point to one channel, and that channel carries bytes from whoever writes to whoever reads, the two processes can talk.

![Two processes, two tables, one channel between them](media/01-channels/two-tables.svg)

That is all inter-process communication is, at this level: a channel with an entry in two tables.
Everything else in the lecture is about what kind of channel it is, how the second process gets its entry, and what the kernel does in the middle.

### A pipeline, seen from the tables

The [pipeline demo](demos/01-channels/pipeline-fds) starts two programs joined by `|`, and looks at their tables in `/proc`.

```text
$ sleep 60 | sleep 60 &
$ ls -l /proc/$(jobs -p)/fd
lrwx------ 1 student student 64 Nov 29 12:09 0 -> /dev/pts/1
l-wx------ 1 student student 64 Nov 29 12:09 1 -> 'pipe:[1880632]'
lrwx------ 1 student student 64 Nov 29 12:09 2 -> /dev/pts/1
$ ls -l /proc/$!/fd
lr-x------ 1 student student 64 Nov 29 12:09 0 -> 'pipe:[1880632]'
lrwx------ 1 student student 64 Nov 29 12:09 1 -> /dev/pts/1
lrwx------ 1 student student 64 Nov 29 12:09 2 -> /dev/pts/1
```

Entry 1 of the first process and entry 0 of the second lead to the same pipe, number 1880632.
The other entries lead to the terminal, as they do in any program started from a shell.

`sleep` does not open anything.
It did not make the pipe, and it did not put it at entry 1.
Somebody arranged the table before `sleep` started, and part 05 shows who, and how.

> **Takeaway.**
> A descriptor is an index in a per-process table, and an entry points to a channel in the kernel.
> Two processes communicate when entries of their two tables lead to the same channel.

## 02. Stream and Block Channels

### Two ways for data to move

Lecture 09 named the two families of channels by what is at the other end: file-like, to a device that keeps data, and socket-like, to another process.
There is a second way to tell them apart, by how the data moves through the channel, and it is the one that matters when the other end is a process.

![Block channels and stream channels](media/02-stream-block/stream-vs-block.svg)

In a **block channel** the data stays where it is, and every byte has a position.
The channel has a file pointer, a seek moves it, and any part of the data can be read in any order, as many times as you like.
A regular file is a block channel, and so are a directory and a block device: a disk or a partition, seen as one long array of blocks.

In a **stream channel** the data passes.
Bytes go in at one end and come out at the other, in the order they went in, and once.
There are no positions, so there is nothing for a seek to move, and what has been received is gone from the channel.
A pipe, a FIFO and a socket are stream channels, and so are character devices: a terminal, a keyboard, a serial line.

| | Block channel | Stream channel |
| --- | --- | --- |
| the data | stays | passes |
| order | any, by position | the order it was sent in |
| reading twice | yes, after a seek | no |
| seek | moves the file pointer | fails with `ESPIPE` |
| size | the size of the file | none |
| the buffer | a copy of a part of the device | the channel itself |
| examples | regular file, directory, disk | pipe, FIFO, socket, terminal |

"Stream" here is the opposite of "block", and says how a channel behaves.
Lecture 11 will meet stream sockets and datagram sockets, which is another distinction, inside one kind of channel; both of those are stream channels in today's sense.

### One program, three channels

The [seek demo](demos/02-stream-block/seek) reads four bytes from its standard input, tries to go back to the beginning, and reads four bytes again.
It is run three times, and what changes is what descriptor 0 leads to.

```text
$ ./seek < digits.txt
descriptor 0 leads to a regular file, of size 17
read(0, buffer, 4) = 4: "0123"
lseek(0, 0, SEEK_SET) = 0
read(0, buffer, 4) = 4: "0123"
$ cat digits.txt | ./seek
descriptor 0 leads to a pipe or a FIFO, of size 0
read(0, buffer, 4) = 4: "0123"
lseek(0, 0, SEEK_SET) refused: Illegal seek
read(0, buffer, 4) = 4: "4567"
$ ./seek
abcdefgh
descriptor 0 leads to a character device, of size 0
read(0, buffer, 4) = 4: "abcd"
lseek(0, 0, SEEK_SET) refused: Illegal seek
read(0, buffer, 4) = 4: "efgh"
```

On the file, the seek works and the same four bytes are read twice.
On the pipe and on the terminal it is refused, and the second read gets the next four bytes: the first four were consumed, and there is no going back for them.
The size is 0 for both, which means "no such thing" and not "empty".

The program is the same in all three runs.
This is the bargain of lecture 09 again: the calls are the same for every channel, and what they do belongs to the channel.

### What the buffer is for

Both kinds of channel keep a buffer in the kernel, and the buffer does a different job in each.

Behind a block channel there is storage, and storage is slow: the pitch of lecture 09 measured a factor of 35,000.
The kernel keeps copies of recently used blocks in memory, reads and writes go to the copies, and the copies are brought in step with the device later.
The buffer is a **cache**: an area of memory that mirrors an area of the device.
It could be thrown away and filled again from the device.

Behind a stream channel there is nothing.
The buffer is where the bytes are, between the moment one end sends them and the moment the other receives them.
The buffer is the channel.
It has to hand bytes out in the order they came in, and it has to deal with a sender and a receiver that work at different speeds.
That is a queue, and the usual way to build one in a fixed piece of memory is a ring buffer.

### The ring buffer

![A ring buffer: what a stream channel is made of](media/02-stream-block/ring-buffer.svg)

A **ring buffer** is an array and three numbers.

```c
struct ring_buffer {
	char buffer[8];
	size_t send_index;	/* where the next byte is put */
	size_t recv_index;	/* where the next byte is taken from */
	size_t filled;		/* how many bytes wait in the buffer */
};
```

Sending puts a byte at `send_index` and moves the index forward.
Receiving takes a byte from `recv_index` and moves that index forward.
An index that reaches the end of the array goes back to 0, so the two chase each other around the array for as long as the channel lives; that is the ring.

Two situations need a decision.

When the buffer is **full**, there is no room for what the sender has.
The sender sleeps until the receiver has taken something out.

When the buffer is **empty**, there is nothing for the receiver.
The receiver sleeps until the sender has put something in.

This is the producer and consumer problem of lab 08, and the solution is the one written there: the mutex of lecture 08 around the three numbers, and a condition variable for each of the two waits.
The [ring-buffer demo](demos/02-stream-block/ring-buffer) builds it, with two threads and a buffer of eight bytes, and prints the buffer after every operation.

```text
$ ./ring-buffer
a ring buffer of 8 bytes, and a message of 14
recv       the buffer is empty: sleep
send 'H'   [H.......]   filled: 1
send 'e'   [He......]   filled: 2
[...]
send 's'   [Hello, s]   filled: 8
send       the buffer is full: sleep
recv 'H'   [.ello, s]   filled: 7
send 't'   [tello, s]   filled: 8
send       the buffer is full: sleep
recv 'e'   [t.llo, s]   filled: 7
send 'r'   [trllo, s]   filled: 8
[...]
recv '!'   [........]   filled: 0
```

The receiver arrives first, finds nothing and sleeps.
The sender fills the eight slots and sleeps in its turn.
From then on every byte the receiver takes makes room for one more, and the ninth byte of the message, the `t`, goes into slot 0, where the `H` was.
The buffer reads `tello, s`, and the receiver still gets `Hello, stream!` in order, because it follows its own index and not the array.

Fourteen bytes went through a buffer of eight.
A stream channel has no limit on how much passes through it, only on how much is in transit at one moment.

The demo is two threads in one process, and the ring buffer is a variable they both see.
Two processes share no variables.
For them the buffer has to be somewhere both can reach, and something has to do the sleeping and the waking: part 03.

> **Takeaway.**
> A block channel leads to data that stays and has positions; its buffer is a cache of a device.
> A stream channel carries data that passes, in order and once; its buffer is the channel, a ring buffer in which a sender waits when it is full and a receiver waits when it is empty.

## 03. Inter-Process Channels

### Talking through what you already have

Two processes that want to exchange a message already have two things in common, and it is worth asking why neither will do.

**A file.**
Both can open the same file.
One writes the message, the other reads it.

**Memory.**
Lecture 03 mapped memory with `mmap()`, and lecture 05 said that a mapping made with `MAP_SHARED` is seen by both a parent and the child it creates, with no copy on write.
One copies the message into the shared page, the other reads it from there.

Both carry the bytes.
What neither does is tell the receiver *when*.
A file that has nothing in it yet is not an error: `read()` returns 0 at once.
Memory that has not been written yet looks like any other memory.

The [three-ways demo](demos/03-inter-process-channels/three-ways) passes one message from a child to its parent in three ways.
In each, the child needs one second before it has something to say, and the parent counts what it did meanwhile.

```text
$ make run
via_file           got "Hello, process!" after 1.00 s:     9,158,420 read calls, 1.00 s of CPU
via_shared_memory  got "Hello, process!" after 1.00 s: 2,021,910,147 looks at a flag, 1.00 s of CPU
via_pipe           got "Hello, process!" after 1.00 s:             1 read call, 0.00 s of CPU
```

![One message, three ways to pass it](media/03-inter-process-channels/three-ways.svg)

All three deliver the message after one second.
Through the file, the receiver called `read()` nine million times to get it.
Through shared memory, it looked at a flag two thousand million times.
Each kept a processor fully busy for the whole second, doing nothing.
Through the pipe it made one call, and used no processor time at all.

Nothing is wrong with files or with shared memory as places to put data.
What is missing is a **notification**: a way for the sender to say "now", and for the receiver to sleep until then.
It can be added.
A semaphore, or a mutex and a condition variable as in lab 08, can be placed in the shared memory itself, and that is how shared memory is used in practice: it is the fastest way to pass a lot of data, because nothing is copied, and the price is that the two processes bring their own synchronization and get it right.

A channel made for communication has the notification built in.

### Two endpoints and a buffer

![An inter-process channel: two endpoints and a buffer](media/03-inter-process-channels/send-receive.svg)

An **inter-process channel** is a stream channel with a process at each end.

It has two **endpoints**, one in each process, and each process holds its endpoint as a file descriptor.
Between the endpoints the kernel keeps a ring buffer.

It has two operations.
**Send** copies bytes from the memory of the sender into the buffer.
**Receive** copies bytes from the buffer into the memory of the receiver.
This lecture uses those two words for every kind of channel; on a pipe or a FIFO they are spelled `write()` and `read()`, and on a socket they can also be spelled `send()` and `recv()`.

The synchronization is the kernel's.
A send into a full buffer puts the sender to sleep, and a receive from an empty buffer puts the receiver to sleep; the kernel wakes each when the other has made that possible.
This is the ring buffer of part 02 with the mutex and the condition variables on the far side of the system call, where neither process can get them wrong.
The sleeping is the blocked state of lecture 07: a process waiting on a pipe is on no run queue and costs nothing, which is the 0.00 seconds of the demo.

Three consequences are worth saying out loud.

The data is **copied twice**, into the kernel and out of it.
That is the cost of not sharing memory, and for most programs it does not matter.

The two processes are **paced** by the buffer.
A fast sender cannot run away from a slow receiver: when the buffer is full, it stops.
Nobody wrote code for that.

And the two processes **need not know each other**.
Each talks to its own endpoint.
The sender does not know who receives, or whether anybody has yet.

### Creating a channel, and attaching to it

Lecture 09 listed the operations of the I/O interface, and "open" was the one that made a channel from a process to something that existed.
For a channel between processes there is no something: the channel is all there is.

So one process **creates** the channel, which brings the buffer into existence, and the other **attaches** to it.
The second process has to say which channel it means, and for that the two need an identifier they both know.
What that identifier is depends on the kind of channel, and it decides which processes can talk at all.

> **Takeaway.**
> A file or a shared page can carry a message, and cannot tell the receiver when it has arrived.
> An inter-process channel is two endpoints and a ring buffer in the kernel, with two operations, send and receive, and the kernel does the waiting and the waking.

## 04. Pipes and Buffers

### One buffer, or four

Inter-process channels come in two shapes.

![One buffer, or four](media/04-pipe-ops/pipe-vs-socket.svg)

A **pipe** has one buffer.
One endpoint is for sending and the other for receiving, and data goes one way.
The two endpoints are called the write end and the read end.
A FIFO is a pipe with a name.

A **socket** channel is a pair of sockets, one in each process, and each socket has a buffer for what it sends and a buffer for what it receives: four buffers.
Either process can send and receive on its one descriptor, and data goes both ways.

Two processes that need a conversation, a request and then a reply, can have it over one pair of sockets, or over two pipes.

### Finding the channel

![Creating a channel, and attaching to it](media/04-pipe-ops/attach.svg)

| Channel | Created with | The other process attaches | Identified by | Who can attach |
| --- | --- | --- | --- | --- |
| pipe | `pipe()` | by being created with the descriptors | nothing: it is inherited | a child, or a sibling |
| FIFO | `mkfifo()`, then `open()` | with `open()` | a path | any process on the machine |
| Unix socket | `socket()`, `bind()`, `listen()` | with `socket()`, `connect()` | a path | any process on the machine |
| network socket | `socket()`, `bind()`, `listen()` | with `socket()`, `connect()` | addresses and ports | any process, on any machine |

A **pipe** has no name.
`pipe()` returns two descriptors, one for each end, to the process that calls it, and the only way another process gets one is `fork()`: the child's table is a copy of the parent's.
A pipe therefore connects processes of one family, a parent and a child, or two children of the same parent.

A **FIFO** is a pipe that has a path in the file system.
Any process that knows the path, and has permission, can open it, whoever started it.
The path leads to no data; it is a meeting point.

A **Unix socket** is found through a path as well, and a **network socket** through an address and a port at each end.
Sockets take more setting up, and they reach further.
Lecture 11 is about them.

### A request and a reply, through pipes

The [pipe demo](demos/04-pipe-ops/pipe) creates two pipes and then a child.
The child sends a request and the parent answers with the same text in capitals.

```text
$ ./client_server
pipe() = read end 3, write end 4: to the server
pipe() = read end 5, write end 6: from the server
[server 779111] read(3)  = 7: gogogo
[server 779111] write(6) = 7: GOGOGO
[client 779121] write(4) = 7: gogogo
[client 779121] read(5)  = 7: GOGOGO
```

`pipe()` was called before `fork()`, so both processes have all four descriptors.
Each then closes the two it does not need: the client keeps 4 and 5, the server keeps 3 and 6.

The server's `read(3)` was reached before the client had written anything.
It did not return 0 and it did not fail: it waited, and returned when there were seven bytes to return.

### The same, between strangers

The [FIFO demo](demos/04-pipe-ops/fifo) does the same with two programs that are started separately, in two terminals.

```text
$ ./server
[server] mkfifo("to_server.fifo") done
[server] mkfifo("from_server.fifo") done
[server] open("to_server.fifo", O_RDONLY) ...
```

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

The two programs share no ancestor that prepared anything for them.
What they share is two names, written in a header both include.
Once the FIFOs are open, the calls are those of the pipe demo: the difference between a pipe and a FIFO is in how the ends meet, and nowhere else.

The server stops in `open()`, before any reading.
Opening a FIFO for reading waits until somebody opens it for writing, and the reverse: a FIFO with one end is not a channel yet.

### How much a pipe holds

The buffer of a pipe has a size, and the [pipe-capacity demo](demos/04-pipe-ops/pipe-capacity) finds it by writing into a pipe that nobody reads.

```text
$ ./pipe-capacity
pipe() = read end 3, write end 4
fcntl(4, F_GETPIPE_SZ) = 65536: the size of the buffer

1. nobody reads; write 4096 bytes at a time, without waiting
   16 writes went through: 65536 bytes
   write(4) = -1: Resource temporarily unavailable
   ioctl(3, FIONREAD): 65536 bytes wait in the pipe

2. the same write, allowed to wait; a child reads 4096 bytes after a second
   write(4) = 4096, after 1.00 s
```

64 KiB, on Linux, by default.
In the first half the write end was told not to wait, with `O_NONBLOCK`, so the seventeenth write fails with `EAGAIN` and the program can count.
In the second half the same write is allowed to wait, and it takes exactly as long as the reader takes to make room: one second.

This is "full: the sender sleeps", measured.
It is also why `yes | head -1` ends: `yes` writes for ever, and what stops it from filling the memory of the machine is 64 KiB of buffer and a `write()` that waits.

### When an end closes

A stream has no size, so a reader cannot know from the data that there will be no more.
A pipe tells it another way, and the [pipe-ends demo](demos/04-pipe-ops/pipe-ends) runs the cases.

![When an end of a pipe closes](media/04-pipe-ops/pipe-ends.svg)

```text
$ ./pipe-ends
1. the writer closes its end
   [writer] write(4) = 3, close(4)
   [reader] read(3) = 3: abc
   [reader] read(3) = 0: every write end is closed
2. the same, but the reader kept its copy of the write end
   [writer] write(4) = 3, close(4)
   [reader] read(3) = 3: abc
   [reader] read(3) ... still waiting after 2 seconds
3. nobody has the read end open, and the writer writes
   [writer] killed by signal 13: Broken pipe
4. the same, with SIGPIPE ignored
   [writer] write(4) = -1: Broken pipe
```

**When every write end is closed**, a reader gets whatever is still in the buffer, and after that `read()` returns 0.
On a file, 0 meant the end of the file; on a pipe it means that nobody can send any more.
It is the only end a stream has.

**"Every" is the word that matters.**
After `fork()` the child has its own copy of both ends.
In scenario 2 the reader did not close its copy of the write end, so the pipe still has a writer, the reader itself, and `read()` waits for data that only the reader could send.
The program is stuck for ever, with no error anywhere.
This is the most common mistake in programs that use pipes, and the reason for the rule: close the ends you do not use, as soon as you have them.

**When every read end is closed**, there is nobody to write for.
The kernel sends the writer the signal `SIGPIPE`, which ends the process unless it has arranged otherwise; if it ignores the signal, `write()` fails with `EPIPE`.
Ending the writer is the useful default: in `yes | head -1`, `head` prints one line and exits, and `yes` is stopped by its next write.

> **Takeaway.**
> A pipe has one buffer and carries data one way; a pair of sockets has four and carries it both ways.
> The second process finds a pipe by inheriting it, a FIFO and a Unix socket through a path, and a network socket through addresses and ports.
> A pipe holds 64 KiB, a full pipe makes the writer wait, and a pipe that has lost every writer says so with a `read()` of 0: close the ends you do not use.

## 05. Redirection

### Changing the table, not the program

A program writes to its standard output with `printf()`, and `printf()` ends in `write(1, ...)`.
The number 1 is fixed in the C library.
Where entry 1 leads is not fixed anywhere: it is whatever the table says when the call is made.

**Redirection** is changing where an entry leads.
The call that does it is `dup2()`.

```c
int dup2(int oldfd, int newfd);
```

`dup2(oldfd, newfd)` makes entry `newfd` point to the channel entry `oldfd` points to.
If `newfd` was open, it is closed first.
Afterwards the two entries lead to one channel, as after the `dup()` of lecture 09, with the difference that the caller chose the number.

The [redirect demo](demos/05-redirect/redirect-stdout) redirects its own standard output, and reports each step on the standard error.

```text
$ ./redirect_stdout
open("out.txt", O_WRONLY | O_CREAT | O_TRUNC) = 3
dup2(3, 1) = 1
close(3) = 0
puts("Hello, World!") done
$ cat out.txt
Hello, World!
```

`puts()` was called as usual, and nothing appeared on the terminal.
`strace` shows the system call the C library made, the same one it always makes:

```text
write(1, "Hello, World!\n", 14)         = 14
```

Entry 1 led to the file by then, and the bytes went there.

![Redirection: ls > out.txt](media/05-redirect/redirection.svg)

Three steps, and each is one call.
`open()` makes a channel to the file, at the lowest free entry.
`dup2(3, 1)` points entry 1 at it.
`close(3)` removes the entry that is no longer needed; the channel lives on, because entry 1 still refers to it.

### What the shell does for `>`

A program that redirects its own output is a curiosity.
The use of the mechanism is to redirect the output of *another* program, one that was not written for it and cannot be changed, and two rules of the table make that possible.

* `fork()` copies the table.
* `exec()` keeps the table: the program that starts finds the entries as they were left.

So there is a moment, in the child, after `fork()` and before `exec()`, when the process is new and the code is still the shell's.
In that moment the shell arranges the table, and then it runs the program.

The second program of the demo does `ls > out.txt` that way.

```text
$ ./redirect_child_stdout
[parent 779649] open("out.txt") = 3
[child  779650] dup2(3, 1), close(3), exec ls
[parent 779649] the child ended; this line is on the terminal
$ cat out.txt
Makefile
out.txt
README.md
redirect_child_stdout
[...]
```

`ls` wrote its listing to descriptor 1, as it does every time, and the listing is in the file.
The parent's table was never touched, so the parent's last line is on the terminal.

The other redirections of the shell are the same three steps with other numbers.

| Shell | What the child does before `exec()` |
| --- | --- |
| `cmd > file` | `fd = open(file, O_WRONLY \| O_CREAT \| O_TRUNC)`, `dup2(fd, 1)`, `close(fd)` |
| `cmd >> file` | the same, with `O_APPEND` in place of `O_TRUNC` |
| `cmd < file` | `fd = open(file, O_RDONLY)`, `dup2(fd, 0)`, `close(fd)` |
| `cmd 2> file` | as for `>`, with `dup2(fd, 2)` |
| `cmd 2>&1` | `dup2(1, 2)` |

Lecture 09 promised this.
Its lowest-free-entry rule gives an older way to do the same, `close(1)` followed by `open()`, which lands on 1 because 1 is the lowest free entry.
`dup2()` does it in one step, with no moment in which entry 1 is empty and another thread's `open()` could take it.

### The pipe operator

Redirecting to a file needs one process.
`writer | reader` needs two, and a pipe between them, and it is the same idea twice.

![The pipe operator: ./writer | ./reader](media/05-redirect/pipe-operator.svg)

The [implement-pipe demo](demos/05-redirect/implement-pipe) has three programs.
`writer` writes a message to descriptor 1, `reader` reads descriptor 0 until there is no more and prints what came, and neither has a line about pipes.
`manager` plays the shell.

```text
$ ./manager
[manager 779402] pipe() = read end 3, write end 4
[./writer 779403] dup2(4, 1), close(3), close(4), exec
[./reader 779404] dup2(3, 0), close(3), close(4), exec
Message is: Hello, world!
[manager 779402] both children ended
```

1. The manager calls `pipe()`, and has both ends, at 3 and 4.
1. It calls `fork()` twice. Each child has a copy of the table, and so both ends.
1. The first child points its entry 1 at the write end, the second its entry 0 at the read end, with `dup2()`.
   Each then closes entries 3 and 4, and the manager closes its own 3 and 4.
1. Each child calls `exec()`.

What is left is two programs and a pipe: `writer` with a pipe at entry 1, `reader` with the same pipe at entry 0.

The closing in step 3 is not tidiness.
`reader` reads until `read()` returns 0, and part 04 said when that happens: when *every* write end is closed.
After the two calls to `fork()` there are three copies of the write end, in the manager, in the first child and in the second.
`writer` ends and its copy goes; if either of the other two is still open, `reader` waits for ever.

The demo then puts the manager and the shell side by side, under `strace`.
The traces below are cut down to the four calls that matter, with the long arguments left out.

```text
$ strace -f -o trace.txt -e trace=pipe2,clone,dup2,execve ./manager
$ cat trace.txt
781123 pipe2([3, 4], 0)                 = 0
781123 clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, [...]) = 781124
781123 clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, [...]) = 781125
781124 dup2(4, 1)                       = 1
781124 execve("./writer", ["./writer"], [...]) = 0
781125 dup2(3, 0)                       = 0
781125 execve("./reader", ["./reader"], [...]) = 0
```

```text
$ strace -f -o trace.txt -e trace=pipe2,clone,dup2,execve bash -c './writer | ./reader'
$ cat trace.txt
781057 pipe2([3, 4], 0)                 = 0
781057 clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, [...]) = 781058
781057 clone(child_stack=NULL, flags=CLONE_CHILD_CLEARTID|CLONE_CHILD_SETTID|SIGCHLD, [...]) = 781059
781058 dup2(4, 1)                       = 1
781058 execve("./writer", ["./writer"], [...]) = 0
781059 dup2(3, 0)                       = 0
781059 execve("./reader", ["./reader"], [...]) = 0
```

The same calls, with the same arguments, in the same order.
That is what `|` is.

### The pitch, again

`subprocess.Popen(["grep", "a"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)` can now be read.

It calls `pipe()` twice.
It creates a child, and in the child, before `grep` starts, it points entry 0 at the read end of the first pipe and entry 1 at the write end of the second, and closes the rest.
Then it runs `grep`.
In the parent it closes the two ends that went to the child and keeps the other two, the 4 and the 5 of the `lsof` listing, wrapped as `proc.stdin` and `proc.stdout`.

And `sleep 60 | sleep 60`, in part 01, had a pipe at entry 1 of one process and entry 0 of the other, because the shell put it there before either started.

> **Takeaway.**
> Redirection changes where an entry of the descriptor table leads, with `dup2()`, and leaves the program as it is.
> A shell does it in the child, between `fork()` and `exec()`, because the table is copied by the first and kept by the second.
> `a | b` is `pipe()`, two `fork()`s, a `dup2()` in each child, every other copy of the pipe closed, and two `exec()`s.

## 06. Conclusion

The line of Python from the pitch stood for all of this, and every part of the lecture was one piece of it.

* Two processes communicate when entries of their two **descriptor tables** lead to the same channel.
* Channels are **block** channels, where data stays and has positions, or **stream** channels, where data passes in order and once.
* A stream channel is a **ring buffer**: the sender waits when it is full, the receiver waits when it is empty.
* A file or shared memory can carry data between processes and cannot say when it arrived; an **inter-process channel** has two endpoints, **send** and **receive**, and the kernel does the waiting and the waking.
* A **pipe** has one buffer and one direction; a pair of **sockets** has four buffers and both directions.
* The second process finds the channel by **inheritance** for a pipe, through a **path** for a FIFO or a Unix socket, through **addresses and ports** for a network socket.
* A pipe that has lost every writer answers `read()` with 0, and one that has lost every reader answers `write()` with `SIGPIPE`: **close the ends you do not use**.
* **Redirection** points an entry of the table at another channel with `dup2()`, between `fork()` and `exec()`, and `>` and `|` are built from it.

If one thing survives the week, make it this.

> **Takeaway.**
> Processes talk through a buffer that the kernel keeps, with an end in each of their descriptor tables.
> The kernel makes each wait for the other, and whoever sets up the tables decides who talks to whom: the programs only read and write.

## Where this goes next

* **Lab 10**, pipes and redirection, is the practical side of this lecture: `pipe()`, `dup2()`, and a shell that does `>` and `|`.
  Start at [`labs/10-pipes-redirection-full/`](../../labs/10-pipes-redirection-full).
* **The minishell assignment** is this lecture's last part, grown up: a shell with redirections and pipelines of any length.
  It is at [`assignments/minishell/`](../../assignments/minishell).
* **Lecture 11** takes the last two rows of the table of part 04: sockets, addresses and ports, and channels that cross the network.
  It is also where the four buffers are opened up, and where stream sockets are told from datagram sockets.
* **Lecture 09**, behind: the descriptor, the table and the lowest-free-entry rule are that lecture's, and so are `dup()` and what `fork()` does to the table.
* **Lecture 08 and lab 08**, behind: a ring buffer with a sender and a receiver is the producer and consumer problem, and the kernel's pipe is that solution, written once, by people who are paid to get it right.
* **Lecture 07**, behind: a process that waits on an empty pipe is blocked, off the run queue, and wakes when the other end writes.
* **Lecture 06**, behind: `fork()` and `exec()` are that lecture's calls, and the gap between them is where a shell does its work.
* **Lectures 03 to 05**, behind: `mmap()` with `MAP_SHARED` is the shared memory of part 03, and separate address spaces are the reason any of this is needed.

## References

### Manuals

* `man 2 pipe`, `man 7 pipe`, for the capacity, `PIPE_BUF`, and what closing an end does
* `man 3 mkfifo`, `man 7 fifo`
* `man 2 dup`, for `dup2()`
* `man 2 fork`, `man 2 execve`, under what a child inherits and what survives an `exec()`
* `man 2 fcntl`, under `F_GETPIPE_SZ`, `F_SETPIPE_SZ` and `O_NONBLOCK`
* `man 7 signal`, under `SIGPIPE`
* `man 2 mmap`, under `MAP_SHARED`; `man 7 shm_overview`, `man 7 sem_overview`
* `man 3 popen`, and the Python [`subprocess`](https://docs.python.org/3/library/subprocess.html) module
* `man 7 unix`, `man 2 socketpair`, for lecture 11

### Tools

* `lsof -p <PID>` and `ls -l /proc/<PID>/fd`: the channels of a process; two entries with the same `pipe:[N]` are two ends of one pipe
* `strace -f -e trace=pipe2,clone,dup2,execve`: what a shell does for a command line
* `mkfifo`: a FIFO from the command line, to try with `cat` and `echo`
* `/proc/sys/fs/pipe-max-size`: how large a process may make the buffer of a pipe, with `F_SETPIPE_SZ`

### Kernel documentation

* [The `/proc` file system](https://docs.kernel.org/filesystems/proc.html), for `/proc/<PID>/fd`
* [`fs/pipe.c`](https://elixir.bootlin.com/linux/latest/source/fs/pipe.c), the pipe itself: a ring of buffers, a mutex and two wait queues

### Books

* Arpaci-Dusseau, [*Operating Systems: Three Easy Pieces*](https://pages.cs.wisc.edu/~remzi/OSTEP/), chapter 5 (interlude: process API), for why `fork()` and `exec()` are two calls
* Kerrisk, *The Linux Programming Interface*, chapters 43 (interprocess communication overview), 44 (pipes and FIFOs) and 5.5 (duplicating file descriptors)
* Stevens and Rago, *Advanced Programming in the UNIX Environment*, chapter 15 (interprocess communication) and section 3.12 (`dup` and `dup2`)
* Silberschatz, Galvin and Gagne, *Operating System Concepts*, sections 3.4 to 3.7 (interprocess communication, shared memory and message passing, pipes)
* Tanenbaum and Bos, *Modern Operating Systems*, section 2.3 (interprocess communication)

### Worth reading

* Doug McIlroy's [1964 memo](https://www.bell-labs.com/usr/dmr/www/mdmpipe.html), one page, asking for "ways of coupling programs like garden hose"
* Dennis Ritchie and Ken Thompson, [The UNIX Time-Sharing System](https://dsf.berkeley.edu/cs262/unix.pdf), section 5.2 on pipes and section 6 on how the shell implements redirection
* [Pipeline (Unix)](https://en.wikipedia.org/wiki/Pipeline_%28Unix%29), on Wikipedia
