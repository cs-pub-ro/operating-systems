# Instructor Notes: Lecture 11, Network I/O

Notes for whoever delivers this lecture.
Nothing here is addressed to students.

## Shape of the delivery

The slot is 100 minutes: 50, a 10-minute break, 50.
In practice it is 40 + 10 + 40.
Plan for 80 minutes of content and treat the rest as spare.

The lecture follows [`STORYLINE.md`](STORYLINE.md); the storyline figure is the third slide of the live deck, and it is worth putting it back up at the break and at the end.
Open from lecture 10's last line, "channels that leave the machine", and from the last two rows of its table of channels.

The spine is the descriptor table of a server.
The pitch shows it with four sockets and does not explain them, part 03 explains them, and part 05 shows what the server does with them.
Draw a table of seven entries on the board during the pitch, keep it for the whole lecture, and write "listening" and "connection" next to the entries when part 03 gets there.

The second thread is the buffer.
Lecture 10 drew a ring buffer with a sleeping sender and a sleeping receiver; part 01 draws four of them, and part 04 fills one.
Use the same drawing as last week.

The pitch is answered at the end of the first half, before the break.
Say at the start that it will be.

| Block | Part | Minutes | Notes |
| --- | --- | ---: | --- |
| 1 | 00. Pitch | 8 | The count by type on a chat client or a browser; `./server` and three `nc` clients; `lsof` on the server; the one-port figure. |
| 1 | 01. Reminder: pipes and sockets | 7 | The pipes-vs-sockets figure, against last week's; the socket-structure figure; `./socket-fds`, read part by part. |
| 1 | 02. Types of sockets | 8 | The local-vs-network figure; ask for a guess, then `./ping-pong unix` and `./ping-pong tcp`; one `ping`. |
| 1 | 03. Socket operations, to *one socket for each client* | 17 | The client-server figure, quickly; the sequence figure, drawn; the Unix pair in two terminals; the TCP pair; the pitch listing again. |
| none | *break* | 10 | |
| 2 | 03. Socket operations, datagrams | 6 | The stream-vs-datagram figure; the UDP pair; the client with no server. |
| 2 | 04. Socket buffers | 15 | The send-recv figure; `send-until-full` in three terminals, the main demo of the half; `./boundaries`. |
| 2 | 05. Multiple clients | 16 | `./server serial` with two `nc` clients; `./clients` against the four modes; the serving figure; one sentence on `epoll`. |
| 2 | 06. Conclusion | 3 | The pitch listing a last time; leave the takeaway slide up during questions. |

## Words

Four choices of vocabulary run through the material, and it helps to make them out loud.

* **Stream, twice.**
  Lecture 10 used "stream channel" for any channel where data passes in order and once, as opposed to a block channel.
  In that sense every socket is a stream channel, a datagram socket included.
  This lecture uses "stream socket" for `SOCK_STREAM`, as opposed to a datagram socket.
  Say once that the word has two uses, and that from here on it means `SOCK_STREAM`.
* **Listening socket and connection socket.**
  The skeleton of this lecture called the first one the "server socket" or "manager socket".
  The material uses "listening socket", which is what `ss` and `lsof` print (`LISTEN`), and "connection socket" for what `accept()` returns.
* **Unix socket and network socket.**
  "Local socket", "Unix domain socket" and `AF_UNIX` are the same thing; "Internet socket", "Berkeley socket", `AF_INET` are the other.
  Strictly, "Berkeley sockets" is the name of the whole interface, Unix sockets included; do not lean on the term.
* **TCP and UDP** are named and not explained.
  For this course TCP is "the protocol of a stream network socket" and UDP "the protocol of a datagram network socket".
  Handshakes, retransmission and congestion control belong to the networking course; say so when asked.

## Which demos to run live

Every network demo uses port 4242 on the loopback address, so stop each server before starting the next.
Have four terminals open for the pitch, three for `send-until-full`, and two otherwise.
The numbers in the slides come from a laptop with 24 CPUs and Linux 6.14; the timings will differ on the lecture machine and their order will not.

* **`00-pitch/socket-pipe-fds`**: on a chat client or a browser started before the lecture, `pidof`, then the `awk` count on the process with the most descriptors.
  Point at `unix` and at `IPv4`, and say that these are the lecture.
* **`00-pitch/server-fds`**: `./server`, then `nc localhost 4242` in three terminals, one after the other.
  Read the three greetings.
  Then `lsof -p <PID> -a -d 0-1023` on the server.
  Ask where descriptors 4, 5 and 6 came from, and what 3 is for; do not answer.
  Leave the listing in a terminal that you will not clear: it comes back at the end of part 03.
* **`01-reminder/socket-fds`**: run it and stop at each of the four parts.
  At part 2, ask why two sizes.
  At part 4, ask what a pipe would have done with the second message.
* **`02-socket-types/local-vs-network`**: ask which is faster and by how much, then run both.
  Students expect either no difference or a factor of a hundred.
  Then `ping -c 3` to a public host, and compare microseconds with milliseconds.
* **`03-socket-ops/unix`**: `./server` and let it sit at `accept(3) ...`; `ls -l socket_channel` in the other terminal; then `./client` twice.
  Underline `accept(3) = 4`.
  Stop the server and run `./client` once more for *connection refused*.
* **`03-socket-ops/net-stream`**: the same two commands.
  Put the two sources side by side, `diff ../unix/server.c server.c`, and show that the difference is the address.
  If a second machine is on the same network, run `./client <IP>` from it; it is worth the minute.
* **`03-socket-ops/net-dgram`**: `./server`, `./client` twice, and point at the descriptor: 3 both times.
  Then stop the server and run `./client`: `sendto()` returns 7, and two seconds pass.
  Ask what the client knows at that point.
* **`04-socket-buffers/send-until-full`**: `./server`, then `./client`.
  Let the number sit there for a few seconds and ask what the client is doing.
  `ps -o pid,stat,wchan:22,cmd -C client` in the third terminal, then ENTER in the first.
  Ask how long the longest `send()` took before the client prints it.
* **`04-socket-buffers/boundaries`**: ask what the first `recv()` returns before running.
  Most of the room says `one`.
* **`05-multiple-clients/echo-server`**: `./server serial` with two `nc` clients first; type in the second and wait.
  Stop the first with `Ctrl+C` and the answer appears.
  Then `./clients` against `serial`, `threads` and `pool`; ask for the pool's time before running it, given four workers and 100 ms.
  `processes` gives the same numbers as `threads`; run it only if there is time.

## What students get wrong

* **"A socket is a network thing."**
  Most sockets on a desktop are Unix sockets, to processes on the same machine.
  The count in the pitch is the cure.
* **"The server sends and receives on the socket it created."**
  It never does, for a stream socket.
  The listening socket is passed only to `accept()`, and the data goes through what `accept()` returns.
  Expect `recv(listen_fd, ...)` in lab 11; on a network socket it fails with *transport endpoint is not connected*.
* **"Each client connects to a different port of the server."**
  All connect to the same port.
  The connections differ in the client's address and port, and the kernel uses all four values to find the socket.
* **"`accept()` creates the connection."**
  The kernel completes connections by itself and queues them; `accept()` takes one from the queue.
  The second `nc` client of the serial server is connected and unanswered, which shows it.
* **"The client has to `bind()`."**
  It may, and it does not need to: the kernel gives it a port at `connect()`.
* **"`send()` returns when the other side has received."**
  It returns when the bytes are in the buffer.
  `send-until-full` sends 95,232 bytes to a server that has received none.
* **"One `send()` is one `recv()`."**
  On a stream socket it is not, in either direction.
  `boundaries` shows `onet`.
  Expect this bug in every lab solution that reads a line or a fixed-size record with one `recv()`.
* **"`recv()` returns 0 when there is nothing to read."**
  It waits when there is nothing to read.
  It returns 0 when the other end has closed.
  The same confusion existed for pipes in lecture 10.
* **"UDP is the fast one, TCP the slow one."**
  The difference that matters here is what is promised, and how many sockets the server has.
* **"A datagram that is sent arrives."**
  `sendto()` to no server returns 7.
* **"Loopback does not go through the network."**
  It skips the card and the wire and still goes through the stack; `ping-pong` measures that.
* **"More threads is always faster."**
  With a request that sleeps, yes, up to the limits of memory.
  With a request that computes, no more than the number of processors; this is the *Going further* item of the echo server, and lecture 07.
* **"The pool is the slow one."**
  It is the one with a bound.
  Ask what the `threads` server does with 50,000 clients.
* **"The path of a Unix socket holds the data."**
  It has size 0, like a FIFO, and it is only the address.

## Things that go wrong in the room

* Port 4242 is in use, usually by a server left running from the previous demo.
  `ss -ltnp 'sport = :4242'` says who has it.
  `bind()` fails with *address already in use*.
* `nc` is not the same program everywhere.
  The OpenBSD one (Ubuntu's `netcat-openbsd`) takes `nc -l 4242` or `nc -l -p 4242`; the traditional one needs `-p`; `ncat` from Nmap takes `ncat -l 4242`.
  Check before the lecture which one the machine has.
* On a machine where `localhost` resolves to the IPv6 address `::1` first, a client reaches the IPv4-only servers of these demos only after a failed first attempt, or not at all.
  Use `nc 127.0.0.1 4242` there.
* The OpenBSD `nc` does not exit when its input ends; it waits for the server to close.
  In scripts use `nc -N`, and by hand stop it with `Ctrl+C`.
* The server of the pitch never closes a connection.
  Clients that were stopped still show in its `lsof` listing; restart it for a clean table.
* `lsof` prints warnings about file systems it cannot `stat()`, on machines with containers or FUSE mounts.
  Add `2> /dev/null`, or use `ls -l /proc/<PID>/fd` and `ss`.
* `pidof -s` on a browser or a chat client returns a helper process with a handful of descriptors.
  Use `pidof` without `-s` and pick the process with the most entries in `/proc/<PID>/fd`.
* The chat application's network socket is in a helper process, and may be IPv6.
  `lsof -c <name> -a -i` finds it wherever it is.
* The `unix` server leaves `socket_channel` behind when it is stopped; it removes the path itself at the next start, and `make clean` removes it.
* A firewall on the lecture machine blocks port 4242 from other machines.
  The demo across two machines needs it open; everything on loopback works regardless.
* `ping` to a public address is blocked on some networks.
  Use the gateway, or any host of the university, or skip the line and state the order of magnitude.
* `./ping-pong tcp` right after another server used port 4242 works, because of `SO_REUSEADDR`; without that option `bind()` would fail for about a minute.
* The 95,232 of `send-until-full` is for 1,024-byte sends on this kernel.
  Another kernel version or another `CHUNK` gives another number; the stop is what matters.
  Over TCP the number is larger and varies from run to run, because the kernel resizes those buffers.
* In `send-until-full`, the running total is printed on one line with `\r`.
  In a terminal that is recorded or piped, it looks like one very long line.
* `./clients 1000` against the serial server takes 100 seconds.
  Do not run it.
* `./clients` with more than about a thousand clients runs into the limit on open files (`ulimit -n`), on either side.
  The program refuses more than 1,000.
* In `processes` mode, `kill <PID>` of the main process leaves the children running and serving; `Ctrl+C` in its terminal stops all of them, because the terminal sends the signal to the whole group.
  Use `Ctrl+C`.
* The order of the `[worker N]` lines differs from run to run.
  The four workers start in any order.

## Cuts, if you are behind

In order, the first things to drop:

1. The `ping` line and the `processes` mode of the echo server.
1. The helper-process part of the first pitch demo; keep the count.
1. `net-stream` live: say "the same six calls, with a port", and show the `diff` of the two servers on a slide.
1. `socket-fds` live; show its output on the slide.
1. `ping-pong`; state the three numbers from the figure.
1. The datagram demo with no server; keep the figure and the one-socket point.

Do not cut the server of the pitch, the Unix socket pair, `send-until-full`, `boundaries` or the `serial` against `pool` comparison: those are the lecture's five load-bearing demonstrations.

## Links to the rest of the course

Say these explicitly.

* Lecture 04's separate address spaces are why channels exist, and separate machines make the point stronger: there is no memory to share at all.
* Lecture 06's threads and processes are the two ways to give each connection a flow of execution, with the same trade between sharing and isolation.
* Lecture 07's blocked state is where a thread in `accept()`, `recv()` or a full `send()` is; the pool is a scheduler in miniature.
* Lecture 08's mutex and condition variables, and lab 08's producer and consumer, are the queue of the pool; two full socket buffers are its deadlock.
* Lecture 09's descriptor, table and lowest-free-entry rule are what `socket()` and `accept()` follow; a `read()` that waits for a disk is the short version of a `recv()` that waits for a process.
* Lecture 10's inter-process channel, ring buffer, `SIGPIPE`, and `read()` returning 0 all carry over unchanged; its table of four channels is the starting point of part 01.
* Lecture 02's cost of a system call is part of the 3 microseconds of `ping-pong`: a round trip is four calls and two context switches.
* Lab 11 is the practical side of this lecture.
* Lecture 12 is about applications made of several processes, which talk through these sockets.

## Further demos worth writing

* **A `poll()` server**: a fifth mode of the echo server, one thread for every client, as the bridge to event-driven I/O.
* **Throughput**: one gigabyte through a pipe, a Unix socket and a TCP socket on loopback, to go with the round trips of `ping-pong`.
* **Message framing**: `recv_all()` and a length prefix, the fix for what `boundaries` shows; perhaps better left to lab 11.
* **The two-buffer deadlock**: a client and a server that each send 1 MiB before receiving anything.
* **`SO_REUSEADDR`**: a server restarted without it, with `ss` showing the connection in `TIME-WAIT`.
* **Passing a descriptor over a Unix socket**: `SCM_RIGHTS`, promised in lecture 10's notes.
* **An HTTP request by hand**: `nc example.com 80` and a typed `GET`, to show that a protocol is an agreement about the bytes.
* **A pre-fork server**: a pool of processes that all call `accept()` on one inherited listening socket.
