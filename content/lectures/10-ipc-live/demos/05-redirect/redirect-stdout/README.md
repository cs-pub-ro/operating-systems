# Demo: Redirecting the Standard Output

`redirect_stdout` sends its own output to `out.txt`.
`redirect_child_stdout` does it to a child, and then runs `ls` in the child: `ls > out.txt`, by hand.
The steps are reported on the terminal.

## Run

```console
make
./redirect_stdout
cat out.txt
./redirect_child_stdout
cat out.txt
```

## Ask

* `puts()` was called. Where did the line go, and which system call carried it?
* What does `dup2(3, 1)` change? What does `close(3)` leave?
* Does `ls` know that it writes to a file?
* Where in the program is the `dup2()`: before `fork()`, after `exec()`, or between? Why there?
* Why is the parent's last line on the terminal?
