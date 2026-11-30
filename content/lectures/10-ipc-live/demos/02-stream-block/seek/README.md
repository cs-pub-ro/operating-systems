# Demo: One Program, Three Channels

`seek` reads four bytes from descriptor 0, goes back to the start with `lseek()`, and reads four bytes again.
Write down what the second read returns, before each run.

## Run

```console
make
./seek < digits.txt
cat digits.txt | ./seek
./seek                # then type abcdefgh and ENTER
```

## Ask

* On which of the three does the seek work?
* What does the second `read()` return on the pipe, and where did the first four bytes go?
* What size does `fstat()` report for the pipe? What does that number mean?
* The terminal is a device. Which of the other two does it behave like?
