# Demo: One Message, Three Ways to Pass It

A child sends one message to its parent, one second after it starts: through a file, through shared memory, through a pipe.
The parent counts what it did while it waited.
Guess the first number before running.

## Run

```console
make
make run
```

## Ask

* When does the message arrive, in each of the three?
* What did the receiver do for that second, in each?
* How much CPU time did each receiver use?
* What do the file and the shared page lack, that the pipe has?
