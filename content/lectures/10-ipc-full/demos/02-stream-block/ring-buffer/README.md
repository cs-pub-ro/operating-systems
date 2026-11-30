# Demo: A Ring Buffer, Built by Hand

A stream channel built by hand: a buffer of eight bytes, a thread that sends, a thread that receives, and a print of the buffer after every operation.

## Goal

See what a stream channel is made of: how a fixed array carries any amount of data in order, and what the two ends do when it is full and when it is empty.

## Background

A **ring buffer** is an array and three numbers.

```c
struct ring_buffer {
	char buffer[CAPACITY];
	size_t send_index;	/* where the next byte is put */
	size_t recv_index;	/* where the next byte is taken from */
	size_t filled;		/* how many bytes wait in the buffer */
};
```

Sending puts a byte at `send_index` and advances it; receiving takes a byte from `recv_index` and advances it.
An index that reaches the end of the array goes back to 0: `index = (index + 1) % CAPACITY`.

The two ends work at their own speed, so two cases have to be handled.
A sender that finds the buffer full waits until there is room, and a receiver that finds it empty waits until there is data.
This is the producer and consumer problem of lab 08, solved the way it was solved there: a mutex around the three numbers, a condition variable `not_full` for the sender to wait on and a condition variable `not_empty` for the receiver.

In the demo the sender is fast, it sends the 14 bytes of `Hello, stream!` one after another, and the receiver is slow, it takes a byte every 50 milliseconds.
The receiver is started first.

A line of the output shows the buffer slot by slot, with a dot for a slot that holds nothing.

## Build and run

```console
make
./ring-buffer
```

## Results and explanations

```text
$ ./ring-buffer
a ring buffer of 8 bytes, and a message of 14
recv       the buffer is empty: sleep
send 'H'   [H.......]   filled: 1
send 'e'   [He......]   filled: 2
send 'l'   [Hel.....]   filled: 3
send 'l'   [Hell....]   filled: 4
send 'o'   [Hello...]   filled: 5
send ','   [Hello,..]   filled: 6
send ' '   [Hello, .]   filled: 7
send 's'   [Hello, s]   filled: 8
send       the buffer is full: sleep
recv 'H'   [.ello, s]   filled: 7
send 't'   [tello, s]   filled: 8
send       the buffer is full: sleep
recv 'e'   [t.llo, s]   filled: 7
send 'r'   [trllo, s]   filled: 8
send       the buffer is full: sleep
recv 'l'   [tr.lo, s]   filled: 7
send 'e'   [trelo, s]   filled: 8
send       the buffer is full: sleep
recv 'l'   [tre.o, s]   filled: 7
send 'a'   [treao, s]   filled: 8
send       the buffer is full: sleep
recv 'o'   [trea., s]   filled: 7
send 'm'   [tream, s]   filled: 8
send       the buffer is full: sleep
recv ','   [tream. s]   filled: 7
send '!'   [tream! s]   filled: 8
recv ' '   [tream!.s]   filled: 7
recv 's'   [tream!..]   filled: 6
recv 't'   [.ream!..]   filled: 5
recv 'r'   [..eam!..]   filled: 4
recv 'e'   [...am!..]   filled: 3
recv 'a'   [....m!..]   filled: 2
recv 'm'   [.....!..]   filled: 1
recv '!'   [........]   filled: 0
```

The exact interleaving can differ from run to run; the three phases do not.

**Empty.**
The receiver gets there first and finds `filled == 0`.
It sleeps on `not_empty`, and is woken by the first send.

**Full.**
The sender puts in eight bytes before the receiver has taken one, finds `filled == CAPACITY`, and sleeps on `not_full`.
From here on the two are locked together: each receive frees one slot and wakes the sender, which fills it and sleeps again.
The fast end has been slowed to the speed of the slow end, and no line of the sender's code says so.

**Around the ring.**
The ninth byte, `t`, goes into slot 0, which the `H` had just left: `[tello, s]`.
Read left to right, the array is nonsense from here on.
The receiver does not read it left to right.
It follows `recv_index`, which is at slot 1 when the `t` arrives and comes around to slot 0 seven receives later, so it gets `H`, `e`, `l`, `l`, `o`, `,`, a space, `s`, and then `t`: the order they were sent in.

Fourteen bytes passed through eight slots.
The size of the buffer limits how much can be in transit at one moment, and says nothing about how much passes in total.

Behind a pipe the kernel keeps this structure, with 64 KiB in place of 8 bytes, and with the mutex and the two waits on its side of the system call.
The `sleep` lines above are what a process is doing when it is blocked in `read()` on an empty pipe, or in `write()` on a full one.

## Going further

* Swap the two `usleep()` calls, so that the sender is slow and the receiver fast.
  Which of the two `sleep` messages do you see now, and how full does the buffer get?
* Set `CAPACITY` to 1, then to 64.
  What changes in the order the bytes arrive in? What changes in how often a thread sleeps?
* Replace the two `while` loops with `if`.
  With one sender and one receiver it still works; the ordered-print demo of lab 08 says why it would not with two of either.
* The demo moves one byte per call.
  Write `rb_send_many()` that copies as many bytes as fit in one go; how many `memcpy()` calls does it need when the free space wraps around the end of the array?

## References

* Lecture 08, part 04, for the mutex; lab 08, `demo-02-ordered-print` and `07-producer-consumer`, for the condition variables
* `man 3 pthread_cond_wait`
* [Circular buffer](https://en.wikipedia.org/wiki/Circular_buffer), on Wikipedia
* [`include/linux/pipe_fs_i.h`](https://elixir.bootlin.com/linux/latest/source/include/linux/pipe_fs_i.h), for `struct pipe_inode_info`: `head`, `tail`, a mutex and two wait queues
