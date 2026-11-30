# Demo: A Pipeline, Seen from the Tables

`jobs -p` is the PID of the first process of the pipeline, and `$!` that of the last.

## Run

```console
sleep 60 | sleep 60 &
ls -l /proc/$(jobs -p)/fd
ls -l /proc/$!/fd
ls -l /proc/$$/fd
```

## Ask

* Which entry of each process leads to a pipe? Is it the same pipe?
* Which way is each end open?
* `sleep` opens nothing. Who put the pipe in its table, and when?
* Does the shell have the pipe in its own table?
