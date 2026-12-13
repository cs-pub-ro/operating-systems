# Demo: The Sockets of a Chat Application

The descriptor table of a large program that is running on this machine, counted by the type of each channel.

## Goal

See that a large application holds dozens of sockets, that most of them are Unix sockets to processes on the same machine, and that a network socket names both of its ends.

## Background

`lsof -p <PID>` lists the open files of a process, and its `TYPE` column says what kind of channel each descriptor leads to.

| `TYPE` | The channel |
| --- | --- |
| `REG` | a regular file |
| `CHR` | a character device, such as a terminal |
| `FIFO` | an end of a pipe or of a FIFO |
| `unix` | a Unix socket |
| `IPv4`, `IPv6` | a network socket |
| `netlink` | a socket to the kernel itself |
| `a_inode` | a kernel object with no file behind it, such as an event queue |

A large graphical application is several processes.
`pidof` prints all of them, and the one with the most descriptors is usually the main one.

## Run

There is nothing to build.
Use any large program that is running: a chat client, a browser, an editor.

```console
pidof Discord
lsof -p <PID> -a -d 0-9999 | awk 'NR > 1 { print $5 }' | sort | uniq -c | sort -rn
lsof -p <PID> -a -U
lsof -c Discord -a -i
```

`-U` keeps the Unix sockets, `-i` the network sockets, and `-c` selects every process with that name.

## Results and explanations

The main process of a chat application:

```text
$ lsof -p 90679 -a -d 0-9999 | awk 'NR > 1 { print $5 }' | sort | uniq -c | sort -rn
     79 REG
     27 unix
     22 a_inode
     15 FIFO
      3 netlink
      1 CHR
```

Of 147 descriptors, 30 are sockets and 15 are ends of pipes.
The 27 Unix sockets lead to other processes on the same machine: the display server, the sound server, and the application's own helper processes.

The network connection is in one of those helpers:

```text
$ lsof -p 90818 -a -i
COMMAND   PID    USER  FD   TYPE  DEVICE SIZE/OFF NODE NAME
Discord 90818 student 27u  IPv4 2021645      0t0  TCP laptop:39160->server:https (ESTABLISHED)
```

The `NAME` column of a network socket gives both ends of the connection: the address and port on this machine, an arrow, and the address and port of the server.
`https` is port 443.
The local port, 39160, was chosen by the kernel when the application connected.

A Unix socket has no such pair of addresses to show, and most of them are listed as `type=STREAM (CONNECTED)`.

## Going further

* Run the count on a browser.
  How many descriptors does its largest process have, and how many are sockets?
* `ss -tnp` lists every connected network socket on the machine, with the process that holds it.
  Which process has the most?
* `ss -xl` lists the Unix sockets that are waiting for clients.
  Find the one of the display server, and the path it is bound to.
* Some `unix` entries are of `type=SEQPACKET` and some of `type=DGRAM`.
  Look them up in `man 2 socket`.

## References

* `man 8 lsof`, under `-i`, `-U` and the `TYPE` column
* `man 8 ss`
