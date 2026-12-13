# Demo: A Socket Is a Descriptor

The program creates five sockets of three kinds, prints the sizes of their buffers, lists its descriptor table, and sends a message each way through one connected pair.

## Run

```console
make
./socket-fds
```

## Ask

* Which descriptors did the calls return, and why those?
* How many buffers does each socket have?
* What does `/proc` show for a socket, where it showed `pipe:[N]` for a pipe?
* `ping` went from 6 to 7 and `pong` from 7 to 6. How many pipes would that have taken?
