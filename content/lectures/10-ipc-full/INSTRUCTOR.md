# Instructor Notes: Lecture 10, Inter-Process Communication

Notes for whoever delivers this lecture.
Nothing here is addressed to students.

## Shape of the delivery

The slot is 100 minutes: 50, a 10-minute break, 50.
In practice it is 40 + 10 + 40.
Plan for 80 minutes of content and treat the rest as spare.

The lecture follows [`STORYLINE.md`](STORYLINE.md); the storyline figure is on the fourth slide, and it is worth putting it back up at the break and at the end.
Open from lecture 09's last line: the other family, where the far end of the channel is a process that answers back.

The spine is one object met three times: the ring buffer built by hand in part 02, the same buffer in the kernel in part 03, and the same buffer measured in part 04.
Draw it once on the board, eight boxes and two arrows, and come back to the same drawing each time.
By part 04 it should have "64 KiB" written under it and a sleeping writer beside it.

The second thread is the descriptor table, which is lecture 09's drawing.
Part 01 redraws it with two processes, and part 05 changes its entries.
If the board has room, keep a table of five entries up for the whole second half and edit it with the chalk for `dup2()`.

Unlike lecture 09's, the pitch is answered in full, by part 05.
Say at the start that it will be, and at the end put the `lsof` listing of Python and `grep` back on the screen and read it again.

| Block | Part | Minutes | Notes |
| --- | --- | ---: | --- |
| 1 | 00. Pitch | 8 | `lsof` on a chat client or a browser, counted by type; `run_grep_input.py`, and `lsof` on the two processes from a second terminal; the popen figure. |
| 1 | 01. Channels, where we left them | 7 | The two-tables figure; `sleep 60 \| sleep 60 &` and the two `ls -l /proc/.../fd`; ask who put the pipe there, and leave it open. |
| 1 | 02. Stream and block channels | 13 | `seek` three ways, with a prediction before the second; the stream-vs-block figure; `ring-buffer`, read slowly; the ring-buffer figure. |
| 1 | 03. Inter-process channels | 12 | Ask for a guess, then `make run` in `three-ways`; the three-ways figure; the send-receive figure. |
| -- | *break* | 10 | |
| 2 | 04. Pipes and buffers | 20 | The pipe-vs-socket and attach figures, quickly; `client_server`; the FIFO pair in two terminals; `pipe-capacity`; `pipe-ends`, the most important demo of the half. |
| 2 | 05. Redirection | 17 | `redirect_stdout`; the redirection figure, drawn; `redirect_child_stdout`; the pipe-operator figure; `manager`; the two traces side by side. |
| 2 | 06. Conclusion | 3 | The `lsof` listing of the pitch again; leave the takeaway slide up during questions. |

## Words

Three choices of vocabulary run through the material, and it helps to make them out loud.

* **Stream against block.**
  A stream channel is one where data passes, in order and once; a block channel is one where data stays and has positions.
  This is not the stream against datagram of sockets, which is a split inside one kind of stream channel and belongs to lecture 11.
  A datagram socket is a stream channel in this lecture's sense, and so is a terminal.
  If somebody who knows `SOCK_STREAM` objects, say that the word is used twice in this field, and that today it means "not seekable".
* **File-like and socket-like** were lecture 09's names for the same two families, by what is at the other end.
  Part 02 says so once and then uses block and stream.
* **Send and receive** are the two operations of a stream channel, as generic words.
  On a pipe they are `write()` and `read()`; `send()` and `recv()` exist for sockets only, and fail on a pipe with `ENOTSOCK`.
  The slides and the figures write the generic words without parentheses and the calls with them.

## Which demos to run live

Everything runs at once, except `pipe-ends`, which takes two seconds on purpose, `three-ways`, which takes three, and the FIFO server, which waits for its client.
Have two terminals open, side by side, for the pitch, for the pipeline and for the FIFO pair.
The numbers in the slides come from a laptop with 12 CPUs and Linux 6.14; the counts of `three-ways` will differ on the lecture machine and the ratios will not.
The `lsof` listing of the chat application in the README was taken on another machine; run it on whatever is open on yours.

* **`00-pitch/socket-pipe-fds`**: `lsof -p <PID> -a -d 0-1023 | less` on a chat client or a browser you started before the lecture, then the `awk` one-liner that counts by type.
  Point at `unix` and `FIFO`, and say that these are the lecture.
* **`00-pitch/subprocess-popen`**: show the `Popen()` line in the source first.
  `python3 run_grep_input.py`, and while it waits, `lsof` on both processes from the second terminal.
  Read the `NODE` column aloud and match the pipes.
  Ask how `grep` got a pipe at 0, and do not answer.
  `run_grep.py` is for the README.
* **`01-channels/pipeline-fds`**: `sleep 60 | sleep 60 &`, then the two `ls -l`.
  Underline the two identical `pipe:[N]`.
  Then `ls -l /proc/$$/fd`: the shell has no pipe.
* **`02-stream-block/seek`**: `./seek < digits.txt` first.
  Ask what the second read returns with `cat digits.txt | ./seek`, then run it.
  Then `./seek` with nothing, and type eight letters.
* **`02-stream-block/ring-buffer`**: run it and scroll back to the top.
  Stop at `[tello, s]` and ask what the receiver will get next.
  Show `rb_send()` and `rb_recv()` in the source: twenty lines, and they are lab 08.
* **`03-inter-process-channels/three-ways`**: before running, ask how many times the receiver will call `read()` on the file in one second.
  Take three guesses, then `make run`.
  Let the room read the three lines.
* **`04-pipe-ops/pipe`**: `./client_server`.
  Ask why 3, 4, 5, 6, which is lecture 09, and which two each process keeps.
* **`04-pipe-ops/fifo`**: `./server` in one terminal and let it sit at `open() ...`; `ls -l *.fifo` in the other, then `./client`.
  Ask what the two programs have in common.
* **`04-pipe-ops/pipe-capacity`**: ask how much a pipe holds, then run.
  The 1.00 s at the end is the point: say "full: the sender sleeps" and tap the drawing.
  Then `yes | head -1`, and ask why `yes` stops.
* **`04-pipe-ops/pipe-ends`**: run it and let the two seconds of scenario 2 pass.
  Show the one-line difference between scenarios 1 and 2 in the source.
  This is the bug students will write in lab 10 and in the minishell assignment; time spent here is saved there.
* **`05-redirect/redirect-stdout`**: `./redirect_stdout`, `cat out.txt`.
  Then `./redirect_child_stdout`, and ask where the parent's last line went, and why.
* **`05-redirect/implement-pipe`**: `./writer`, then `./writer | ./reader`, then `./manager`.
  Then the two `strace` commands, with the two traces in two terminals, side by side.
  It is the best moment of the lecture; do not rush it.

## What students get wrong

* **"A pipe is a file."**
  It has a descriptor and answers to `read()` and `write()`, and that is where it stops: no size, no seek, no second reading.
  `seek` is the cure.
* **"A stream channel means `SOCK_STREAM`."**
  See *Words* above.
* **"Data written to a pipe is lost if nobody is reading yet."**
  It waits in the buffer.
  `pipe-capacity` writes 64 KiB with no reader; `run_grep.py` reads the output of a process that has already ended.
* **"`write()` to a pipe waits for the reader."**
  Only when the pipe is full.
  Until then it returns at once, and the two processes are 64 KiB apart at most.
* **"`read()` returns 0 when the pipe is empty."**
  It waits when the pipe is empty.
  It returns 0 when the pipe is empty and no write end is open.
* **"The writer closed, so the reader will get 0."**
  Only if every copy of the write end is closed, and after `fork()` the reader has one.
  `pipe-ends`, scenario 2.
* **"I closed it in the parent, so it is closed."**
  Each process has its own table since `fork()`.
  A `close()` in one does nothing to the other.
* **"`dup2(a, b)` copies data from `a` to `b`" / "it redirects `a` to `b`".**
  It makes entry `b` point where entry `a` points.
  Read the arguments as "make `b` like `a`"; draw it.
  Most errors in lab 10 are the two arguments swapped.
* **"After `dup2(fd, 1)`, `fd` is gone."**
  Both entries are open, and the original has to be closed.
* **"The redirection has to be in the program."**
  `ls` has no idea.
  The whole point is that it is done to the program, from outside, before it starts.
* **"`exec()` gives the new program a fresh table."**
  It keeps the table, which is what makes redirection possible.
  Expect the question about `O_CLOEXEC`, which is the opt-out, per descriptor.
* **"The shell passes the data from one program to the other."**
  The shell sets up the pipe and steps aside; it holds neither end.
  `ls -l /proc/$$/fd` in the pipeline demo shows a shell with no pipe.
* **"In `a | b`, `a` runs first and then `b`."**
  They run at the same time, paced by the buffer.
  `yes | head -1` could not work otherwise.
* **"Shared memory is a channel."**
  It is a place.
  It has no order, no waiting and no end; `three-ways` shows what is missing.
* **"A pipe is bidirectional."**
  One buffer, one direction.
  A process that reads and writes the same pipe talks to itself.

## Things that go wrong in the room

* The chat application of the pitch is not running, or is not yours.
  Any large graphical program works: a browser, an editor.
  Start one before the lecture and check that `pidof -s` finds it; a browser has many processes, and the main one is the interesting one.
* `lsof` prints a screenful of warnings about file systems it cannot `stat()`, on machines with containers or FUSE mounts.
  Add `2> /dev/null`, as the READMEs' fallback `ls -l /proc/<PID>/fd` needs nothing.
* `lsof` is not installed.
  `ls -l /proc/<PID>/fd` shows the same pairs, as `pipe:[N]`.
* `python` is not a command on a stock Ubuntu; the READMEs say `python3`.
* `jobs -p` prints more than one PID if another job is running in that shell.
  Use a fresh terminal for the pipeline demo.
* `./seek` with no redirection waits for a line.
  If you type fewer than eight characters, the second `read()` waits for a second line; type eight or more.
* The lines of `ring-buffer` between the two `sleep` messages can interleave differently, and on a loaded machine the receiver may not be first.
  The three phases are always there.
* `three-ways` needs a free processor for the two polling programs to show a full second of CPU.
  On a machine with one CPU, or in a container limited to one, the sender and the receiver share it and the counts halve; the lesson stands.
  Under `valgrind` or a sanitizer the counts mean nothing.
* The count of `via_shared_memory` depends on the compiler and on the options; with `-O2` it is several times larger.
  Do not promise the number on the slide.
* `./client` with no server and no FIFOs fails with *No such file or directory*; with FIFOs left over from an interrupted run it waits in `open()`.
  Start the server first, and `make clean` between attempts.
* The size of a pipe is 65,536 bytes by default on Linux.
  On macOS it is 16,384 and can grow, and `F_GETPIPE_SZ` does not exist: `pipe-capacity` is a Linux program.
  A user who holds very many pipes at once gets 4,096-byte pipes; this does not happen in a lecture.
* In `pipe-capacity`, the second half only ends because the reader takes a whole page.
  If you change `CHUNK` live, it will hang; that is an exercise in the README and not something to find out in the room.
* `pipe-ends` prints scenario 3 without a line from the writer.
  That is correct: the writer was killed inside `write()`.
* `strace` is not installed, or `ptrace` is restricted in a container.
  Have the two traces of the README ready on a slide; they are in the full deck.
* The trace of an interactive shell, attached with `strace -p`, shows two pipes and a number of `close()` calls.
  Use `bash -c './writer | ./reader'`, as the README does, which gives the clean trace.
* `./redirect_child_stdout` lists whatever is in the directory, object files included.
  It does not matter, and `out.txt` being in its own listing is a question in the README.

## Cuts, if you are behind

In order, the first things to drop:

1. The `nc` part of the first pitch demo, and `run_grep.py`.
1. The FIFO pair; say that a FIFO is a pipe with a path, and show the attach figure.
1. `redirect_stdout`, the in-process one; go straight to `redirect_child_stdout`.
1. `ring-buffer` live; show the figure and three lines of the reference output.
1. `client_server`; the pitch already showed two pipes.
1. `pipe-capacity`; state the 64 KiB and run `yes | head -1`.

Do not cut the Popen pitch, `seek`, `three-ways`, `pipe-ends` or the two traces of `implement-pipe`; those are the lecture's five load-bearing demonstrations.

## Links to the rest of the course

Say these explicitly.

* Lecture 04's separate address spaces are why any of this exists.
* Lecture 05's `MAP_SHARED` is the shared memory of `three-ways`.
* Lecture 06's `fork()` and `exec()` are two calls, and the gap between them is where redirection happens.
* Lecture 07's blocked state is where a reader of an empty pipe and a writer of a full one are; the 0.00 s of CPU in `three-ways` is that state.
* Lecture 08's mutex, and lab 08's condition variables and producer and consumer, are the ring buffer; the deadlock of that lecture reappears as two FIFOs opened in opposite orders, and as two processes each waiting to write to a full pipe.
* Lecture 09's descriptor, table, lowest-free-entry rule, `dup()` and reference count are used in every part.
  Its `lowest-fd` demo, `close(0)` then `open()`, was the old way to redirect.
* Lecture 02's buffering comes back in `redirect_stdout`: the C library buffers differently when descriptor 1 is a file.
* Lab 10 is the practical side of this lecture, and the minishell assignment is part 05 at full size.
* Lecture 11 is sockets: the four buffers, addresses and ports, and stream against datagram.

## Further demos worth writing

* **A semaphore in shared memory**: `via_shared_memory` with a `sem_t` in the shared page, so that the fourth line of `three-ways` reads "1 wait, 0.00 s of CPU" and shows what the notification costs to add.
* **Throughput**: one gigabyte through a pipe against one gigabyte through shared memory, for the two copies of part 03.
* **The deadlock of two full pipes**: a parent that writes 200 KiB to a child before reading its answer, and `communicate()` as the fix.
* **`socketpair()`**: the request and reply of `client_server` over one channel, as the bridge to lecture 11.
* **A pipeline of three**: `manager` generalized to any number of commands, which is the lab and the assignment; perhaps better left there.
* **`tee` and broadcasting**: three readers on one pipe, each message reaching exactly one of them.
* **Passing a descriptor over a Unix socket**: `SCM_RIGHTS`, the one way to get a pipe end into a process that did not inherit it; for lecture 11.
* **`splice()`**: moving data from a pipe to a file without bringing it to user space, as a follow-up to lecture 02's `sendfile()`.
