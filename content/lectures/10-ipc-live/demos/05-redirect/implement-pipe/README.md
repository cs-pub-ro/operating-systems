# Demo: The Pipe Operator, Written Out

`writer` writes to descriptor 1 and `reader` reads descriptor 0; neither knows about pipes.
`manager` connects them, as the shell does for `|`.

## Run

```console
make
./writer
./writer | ./reader
./manager
strace -f -o trace.txt -e trace=pipe2,clone,dup2,execve ./manager
cat trace.txt
strace -f -o trace.txt -e trace=pipe2,clone,dup2,execve bash -c './writer | ./reader'
cat trace.txt
```

## Ask

* Which four calls does the manager need, and in which order?
* After the two `fork()`s, how many descriptors are open on the write end of the pipe?
* Why does the manager close both ends? What would `reader` do if it did not?
* Compare the two traces. What does the shell do that the manager does not?
