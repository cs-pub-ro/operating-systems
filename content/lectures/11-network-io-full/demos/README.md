# Demos

The programs and commands run during the lecture, one directory per part.
Each demo has a `README.md` with what it shows, how to build and run it, the output to expect and what the output means.

| Demo | Shows |
| --- | --- |
| [`00-pitch/`](00-pitch) | How many of a program's channels are sockets, and a server whose descriptor table grows by one for every client. |
| [`01-reminder/`](01-reminder) | Sockets of several kinds as entries in a descriptor table, with two buffers each, and one pair that carries data both ways. |
| [`02-socket-types/`](02-socket-types) | The same exchange over a Unix socket and over a network socket, timed. |
| [`03-socket-ops/`](03-socket-ops) | A request and a reply through a Unix socket, a stream network socket and a datagram network socket. |
| [`04-socket-buffers/`](04-socket-buffers) | A client that sends until it is put to sleep, and what `recv()` returns on a stream and on a datagram socket. |
| [`05-multiple-clients/`](05-multiple-clients) | An echo server that serves its clients one at a time, with a process or a thread each, or with a pool of workers. |

Every demo that has sources builds with `make`.
`utils/utils.h` holds the shared `DIE()` macro.

All the network demos use port 4242 on this machine, so run one server at a time.
The clients are the programs in the same directory, or `nc` (netcat), which connects to an address and sends what is typed.

The numbers in the READMEs were measured on a laptop with 24 CPUs, running Linux 6.14.
Yours will differ; the order of magnitude between them is what to look at.
