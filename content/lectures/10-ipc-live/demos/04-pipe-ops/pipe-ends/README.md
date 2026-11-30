# Demo: When an End of a Pipe Closes

Four scenarios.
In the first two a parent writes `abc` and closes, and a child reads until `read()` returns 0.
In the last two nobody has the read end open, and a child writes.
Scenario 2 takes two seconds.

## Run

```console
make
./pipe-ends
```

Then find, in `pipe-ends.c`, the one line that separates scenario 1 from scenario 2.

## Ask

* How does the reader learn that there will be no more data?
* In scenario 2 the writer closed its end too. Who still has a write end open?
* What would this program do without the two-second limit? Would there be an error?
* What happens to a writer that has no reader? Why is that a good default for `yes | head -1`?
