# Exercise 04: Talk to a Calculator

**Tools:** GCC, Make, bc, strace

**Directory**: `04-bc-largest/`

## Goal

Send formulas to `bc`, read the result of each one, and print the formula with the largest result.
After this exercise you will be able to hold a two-way conversation with another program, through two pipes.

## Background

Some programs are useful as helpers: you send them a request, they send back an answer, and they wait for the next request.
`bc` is a calculator that works this way, and so are a spell checker, a database client and `git cat-file --batch`.
Starting the helper once and talking to it is much faster than starting it for every request.

`popen()` cannot do this: it gives you one direction, reading or writing.
A pipe carries data one way, so a conversation needs two pipes:

```text
              to_bc                    from_bc
 parent  --------------->  bc  --------------->  parent
 writes formulas      reads 0, writes 1      reads results
```

Each pipe has two ends, so there are four descriptors, and after `fork()` both processes have all four.
Each process uses two of them, and **has to close the other two**.
A reader sees the end of the data only when every descriptor of the write end is closed, in every process.

`fdopen()` turns a descriptor into a `FILE *`, so that you can use `fprintf()` and `fgets()`.
A `FILE *` has a buffer: a formula leaves your program only when the buffer is flushed.

## Your Task

Open `largest.c` and complete the five TODOs.
The list of formulas and `ask_all()`, which sends each formula and reads its result, are given.

1. **Create** the two pipes.
1. **Create** the child.
1. **In the child**, connect the pipes to descriptors 0 and 1, close the four pipe descriptors, and run `bc -l`.
1. **In the parent**, close the two ends that the child uses, and call `fdopen()` on the other two.
1. **Close** both `FILE`s and wait for the child.

## Build & Run

```console
make
./largest
```

## Check Your Work

* The program prints one result for each formula, then the largest, and then it ends.
* Check a result by hand: `echo "1000000 / 13" | bc -l`.
* Run `strace -f -e trace=read,write ./largest 2>&1 | grep -v ENOENT` and follow one formula: the `write` of the parent, the `read` and the `write` of `bc`, the `read` of the parent.
* Remove the `fflush()` call in `ask_all()` and run the program.
  Explain what each of the two processes is waiting for, then put the call back.
* In the child, do not close the write end of the first pipe, and run the program.
  While it waits, run `ls -l /proc/$(pgrep -n bc)/fd` in another terminal.
  Find the descriptor that keeps `bc` waiting, then put the `close()` back.
* Change `"bc"` to `"bcc"` in `execlp()`, run the program, and put it back.
  Explain how the parent found out.
* Discuss with the teaching assistant: `bc` never gets a message that says "no more formulas".
  How does it know when to end?
