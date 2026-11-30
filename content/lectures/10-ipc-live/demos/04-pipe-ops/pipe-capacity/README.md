# Demo: How Much a Pipe Holds

The program fills a pipe that nobody reads, with writes that are told not to wait.
Then it makes one more write, allowed to wait, while a child reads after one second.
Guess the size before running.

## Run

```console
make
./pipe-capacity
yes | head -1
```

## Ask

* How many bytes went in with nobody reading?
* What did the write after that return?
* How long did the last write take, and what was the writer doing meanwhile?
* `yes` writes for ever. What stops it?
