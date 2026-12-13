# Demo: A Sender That Nobody Listens To

The server accepts a connection and does not receive until ENTER is pressed.
The client sends 1 MiB, 1,024 bytes at a time, and prints a running total.
Three terminals, in this directory.

## Run

```console
make
./server                                   # first terminal
./client                                   # second terminal
ps -o pid,stat,wchan:22,cmd -C client      # third terminal
```

Then press ENTER in the first terminal.

## Ask

* The server has received nothing.
  Why did the first `send()` calls return at all?
* Where does the total stop, and where are those bytes?
* What is the client doing while the total does not move?
  Is it using the processor?
* What made it go on?
* How long did the longest `send()` take, and who decided that?
