# Demo 02: The Same, Without popen()

**Directory**: `demo-02-pipe-df/`

`popen()` is a library function, and in the first demo it started a shell just to run one command.
This demo does what `popen()` does, by hand, and without the shell: a pipe made with `pipe()`, a child made with `fork()`, the child's standard output moved to the pipe with `dup2()`, and the command started with `execvp()`.
Shells, build tools and servers run other programs this way.

The output is the one of the first demo, and `read_usage()` is the same.
With the teaching assistant, you will fill in the three TODOs of `df_pipe.c`:

```console
make
./df_pipe
./df_pipe dff
```

Then you will look at what the command has open while it runs, and compare the system calls of the two demos:

```console
./df_pipe sleep 30 &
ls -l /proc/$(pgrep -n sleep)/fd
strace -f -e trace=pipe2,clone,clone3,dup2,execve ./df_pipe
```

Last, you will remove the `close()` of TODO 3 and run the program again.
The question to think about afterwards: `df` printed everything and ended, so why does the program wait for ever when the parent keeps the write end of the pipe open?
