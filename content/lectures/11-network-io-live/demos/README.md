# Demos

The programs and commands run during the lecture, one directory per part.
Each holds the sources, the commands to run, and the question to ask about the result.

| Demo | Shows |
| --- | --- |
| [`00-pitch/`](00-pitch) | The channels of a large program, by type; a server with one more descriptor for each client. |
| [`01-reminder/`](01-reminder) | Sockets as entries of a descriptor table, with two buffers each. |
| [`02-socket-types/`](02-socket-types) | A round trip over a Unix socket and over a network socket, timed. |
| [`03-socket-ops/`](03-socket-ops) | A request and a reply through a Unix socket, a TCP socket and a UDP socket. |
| [`04-socket-buffers/`](04-socket-buffers) | A sender put to sleep by full buffers; what `recv()` returns. |
| [`05-multiple-clients/`](05-multiple-clients) | An echo server, one client at a time or many at once. |

Every demo that has sources builds with `make`.
`utils/utils.h` holds the shared `DIE()` macro.
All the network demos use port 4242, so run one server at a time.
