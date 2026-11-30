# Demo: The Channels of a Chat Application

The descriptor table of a large application, read for one column: what kind of thing is at the other end of each channel.

## Goal

See that a real program has many channels that do not lead to files, and that a good part of them lead to other processes.

## Background

[`lsof`](https://man7.org/linux/man-pages/man8/lsof.8.html) lists the open files of a process, and with `-a -d 0-1023` it keeps only the entries of the file descriptor table.
Lecture 09 used it on a shell and on a browser.
The `TYPE` column says what the channel leads to.

| `TYPE` | The channel leads to |
| --- | --- |
| `REG` | a regular file |
| `DIR` | a directory |
| `CHR` | a character device: a terminal, `/dev/null`, a graphics card |
| `FIFO` | a pipe or a FIFO |
| `unix` | a Unix socket: another process on this machine |
| `IPv4`, `IPv6` | a network socket: another process, possibly on another machine |
| `a_inode` | a kernel object with no file behind it, used for waiting and for notifications |

## Run

There is nothing to build.
Pick an application that is running on your machine; a chat client or a browser will do.

```console
lsof -p $(pidof -s Discord) -a -d 0-1023
lsof -p $(pidof -s Discord) -a -d 0-1023 | awk 'NR > 1 { print $5 }' | sort | uniq -c
```

The second command counts the entries of each type.
If `lsof` is not installed, `ls -l /proc/<PID>/fd` shows the same table, with `pipe:[N]` and `socket:[N]` for the last two families.

For a network socket, start a server and a client with `nc`, in two terminals, and list them from a third.

```console
nc -l -p 12345                              # first terminal: the server
nc localhost 12345                          # second terminal: the client
ps -f -C nc                                 # third terminal
lsof -p <PID of the server> -a -d 0-1023
lsof -p <PID of the client> -a -d 0-1023
```

## Results and explanations

The first 39 descriptors of a chat application:

```text
$ lsof -p $(pidof -s Discord) -a -d 0-1023
COMMAND    PID    USER  FD      TYPE             DEVICE SIZE/OFF    NODE NAME
Discord 179400 student  0r       CHR                1,3      0t0       5 /dev/null
Discord 179400 student  1u      unix 0x0000000000000000      0t0    6038 type=STREAM (CONNECTED)
Discord 179400 student  2u      unix 0x0000000000000000      0t0    6039 type=STREAM (CONNECTED)
Discord 179400 student  3u   a_inode               0,16        0      70 [eventpoll:12]
Discord 179400 student  4u      unix 0x0000000000000000      0t0 1623176 type=SEQPACKET (CONNECTED)
Discord 179400 student  5r       REG                7,3 10467680     380 /snap/discord/262/usr/share/discord/icudtl.dat
Discord 179400 student  6r       REG                7,3   718769     450 /snap/discord/262/usr/share/discord/v8_context_snapshot.bin
Discord 179400 student  7r       REG                7,3   167677     375 /snap/discord/262/usr/share/discord/chrome_100_percent.pak
Discord 179400 student  8r       REG                7,3   259832     376 /snap/discord/262/usr/share/discord/chrome_200_percent.pak
Discord 179400 student  9r       REG                7,3   497937     398 /snap/discord/262/usr/share/discord/locales/en-US.pak
Discord 179400 student 10r       REG                7,3  6023504     448 /snap/discord/262/usr/share/discord/resources.pak
Discord 179400 student 11r       CHR                1,9      0t0      10 /dev/urandom
Discord 179400 student 12u   a_inode               0,16        0      70 [eventfd:55]
Discord 179400 student 13u      unix 0x0000000000000000      0t0 1609918 type=STREAM (CONNECTED)
Discord 179400 student 14u      unix 0x0000000000000000      0t0 1615848 @6e5e2 type=SEQPACKET (CONNECTED)
Discord 179400 student 15u   a_inode               0,16        0      70 [eventfd:56]
Discord 179400 student 16r      FIFO               0,15      0t0 1600332 pipe
Discord 179400 student 17w      FIFO               0,15      0t0 1600332 pipe
Discord 179400 student 18r       REG               0,24     4096   21244 /sys/devices/virtual/tty/tty0/active
Discord 179400 student 19u      unix 0x0000000000000000      0t0 1600333 type=STREAM (CONNECTED)
Discord 179400 student 20u      unix 0x0000000000000000      0t0 1600334 type=STREAM (CONNECTED)
Discord 179400 student 21u      unix 0x0000000000000000      0t0 1613225 type=STREAM (CONNECTED)
Discord 179400 student 22u       CHR            226,129      0t0    1311 /dev/dri/renderD129
Discord 179400 student 23u       CHR            226,129      0t0    1311 /dev/dri/renderD129
Discord 179400 student 24u       CHR            226,129      0t0    1311 /dev/dri/renderD129
Discord 179400 student 25u       CHR            226,129      0t0    1311 /dev/dri/renderD129
Discord 179400 student 26u       CHR            226,128      0t0    1303 /dev/dri/renderD128
Discord 179400 student 27u   a_inode               0,16        0      70 [eventpoll:31]
Discord 179400 student 28u       CHR            226,129      0t0    1311 /dev/dri/renderD129
Discord 179400 student 29u       CHR            226,129      0t0    1311 /dev/dri/renderD129
Discord 179400 student 30u       CHR            226,129      0t0    1311 /dev/dri/renderD129
Discord 179400 student 31u   a_inode               0,16        0      70 [eventfd:64]
Discord 179400 student 32u   a_inode               0,16        0      70 [eventpoll:13,33,42]
Discord 179400 student 33u   a_inode               0,16        0      70 [eventfd:65]
Discord 179400 student 34u      unix 0x0000000000000000      0t0 1623285 type=STREAM (CONNECTED)
Discord 179400 student 35u       REG               0,28        4 1078423 /dev/shm/.org.chromium.Chromium.NWJdDh (deleted)
Discord 179400 student 36u   a_inode               0,16        0      70 [eventfd:66]
Discord 179400 student 37r      FIFO               0,15      0t0 1621428 pipe
Discord 179400 student 38w      FIFO               0,15      0t0 1621428 pipe
[...]
```

Counted by type:

| Type | Entries | Which |
| --- | --- | --- |
| character device | 10 | `/dev/null`, `/dev/urandom`, the graphics card |
| Unix socket | 9 | 1, 2, 4, 13, 14, 19, 20, 21, 34 |
| regular file | 8 | the application's own data files |
| kernel object | 8 | `eventpoll` and `eventfd`, for waiting |
| pipe | 4 | 16 and 17, 37 and 38 |

Eight of 39 entries lead to regular files.
Thirteen, the sockets and the pipes, lead to processes.

Three details are worth a look.

Entries 1 and 2, the standard output and the standard error, are Unix sockets.
Whatever the program prints goes to another process, the one that started it and collects its log.

Entries 16 and 17 have the same `NODE`, 1600332: they are the two ends of one pipe, both open in this process.
A pipe from a process to itself looks pointless, and is a common way for one thread to wake another that is waiting in the kernel.

Entry 35 is a file in `/dev/shm` that has been deleted and is still open: shared memory, of the kind part 03 of the lecture talks about.

With `nc`, the third terminal shows the network sockets of the server, PID 310492, and of the client, PID 310698:

```text
$ lsof -p 310492 -a -d 0-1023
COMMAND    PID    USER FD   TYPE  DEVICE SIZE/OFF NODE NAME
nc      310492 student 0u   CHR  136,30      0t0   33 /dev/pts/30
nc      310492 student 1u   CHR  136,30      0t0   33 /dev/pts/30
nc      310492 student 2u   CHR  136,30      0t0   33 /dev/pts/30
nc      310492 student 3u  IPv4 2815744      0t0  TCP *:12345 (LISTEN)
nc      310492 student 4u  IPv4 2815745      0t0  TCP localhost:12345->localhost:45126 (ESTABLISHED)
$ lsof -p 310698 -a -d 0-1023
COMMAND    PID    USER FD   TYPE  DEVICE SIZE/OFF NODE NAME
nc      310698 student 0u   CHR  136,32      0t0   35 /dev/pts/32
nc      310698 student 1u   CHR  136,32      0t0   35 /dev/pts/32
nc      310698 student 2u   CHR  136,32      0t0   35 /dev/pts/32
nc      310698 student 3u  IPv4 2832204      0t0  TCP localhost:45126->localhost:12345 (ESTABLISHED)
```

The server has a socket that waits for connections on port 12345, and a second one for the connection it accepted.
The client has one, and the two `ESTABLISHED` lines are the two ends of one channel: port 45126 on the client's side, port 12345 on the server's.
Lecture 11 is about these.

## Going further

* Count the types for your browser, and for the terminal emulator you are typing in.
  Which has the larger share of channels to other processes?
* Find the other end of one of the pipes: `lsof | grep <NODE>` lists every process that has that pipe open.
* `ss -x -p` lists the Unix sockets of the machine, each with its number, the number of its peer and the process that holds it.
  Use it to find who reads the standard output of your chat application.
* Start the `nc` pair with `-6` and `::1` in place of `localhost`.
  What changes in the `TYPE` column?

## References

* `man 8 lsof`, `man 5 proc_pid_fd`, `man 8 ss`, `man 1 nc`
* `man 2 eventfd`, `man 7 epoll`, for the `a_inode` entries
