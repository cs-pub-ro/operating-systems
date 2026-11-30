# Demo: A Pipeline, Seen from the Tables

The file descriptor tables of the two processes of a shell pipeline, read from `/proc`.

## Goal

See that the two programs joined by `|` have one pipe in common, as entry 1 of the first and entry 0 of the second, and that neither of them put it there.

## Background

Lecture 09 showed that a file descriptor is an index in a table the kernel keeps for each process, and that `/proc/<PID>/fd` lists the table: one symbolic link per entry, named after the number and pointing to what the entry leads to.
For a file the link shows the path.
For a pipe it shows `pipe:[N]`, where `N` identifies the pipe; two entries with the same `N`, in any two processes, lead to the same pipe.

The shell keeps two PIDs of the last pipeline it started in the background.

| | Is the PID of |
| --- | --- |
| `jobs -p` | the first process of the pipeline |
| `$!` | the last process of the pipeline |

## Run

There is nothing to build.

```console
sleep 60 | sleep 60 &
ls -l /proc/$(jobs -p)/fd
ls -l /proc/$!/fd
ls -l /proc/$$/fd
```

`sleep` is used because it does nothing: it reads nothing and prints nothing, so whatever is in its table was there before it started.

## Results and explanations

```text
$ sleep 60 | sleep 60 &
[1] 779541
$ ls -l /proc/$(jobs -p)/fd
total 0
lrwx------ 1 student student 64 Nov 29 12:09 0 -> /dev/pts/1
l-wx------ 1 student student 64 Nov 29 12:09 1 -> 'pipe:[1880632]'
lrwx------ 1 student student 64 Nov 29 12:09 2 -> /dev/pts/1
$ ls -l /proc/$!/fd
total 0
lr-x------ 1 student student 64 Nov 29 12:09 0 -> 'pipe:[1880632]'
lrwx------ 1 student student 64 Nov 29 12:09 1 -> /dev/pts/1
lrwx------ 1 student student 64 Nov 29 12:09 2 -> /dev/pts/1
```

Each process has the three entries every program starts with.
Five of the six lead to the terminal, `/dev/pts/1`.

Entry 1 of the first process and entry 0 of the second lead to the same pipe, 1880632.
The permissions of the links say which way each is open: `l-wx` is write only, `lr-x` is read only.
What the first process writes to its standard output, the second can read from its standard input, and that is the whole of `|`.

`sleep` has no code that deals with pipes.
It never called `pipe()` and never opened anything.
The table was arranged for it, before it started, by the shell.

The shell's own table has no pipe in it:

```text
$ ls -l /proc/$$/fd
total 0
lrwx------ 1 student student 64 Nov 29 12:09 0 -> /dev/pts/1
lrwx------ 1 student student 64 Nov 29 12:09 1 -> /dev/pts/1
lrwx------ 1 student student 64 Nov 29 12:09 2 -> /dev/pts/1
lrwx------ 1 student student 64 Nov 29 12:09 255 -> /dev/pts/1
```

The shell made the pipe, gave an end to each child, and kept neither.
Part 05 of the lecture shows the calls, and why the shell must not keep them.

## Going further

* Start `sleep 60 | sleep 60 | sleep 60 &`.
  How many pipes are there, and which entries of the middle process lead to them?
* Start `sleep 60 > /tmp/out.txt &` and look at the table of that `sleep`.
  What does entry 1 lead to, and how is it open?
* Run `lsof -p $(jobs -p) -a -d 0-2` on the first pipeline and find the pipe's number in the `NODE` column.
* Run `ls -l /proc/self/fd | cat`.
  Whose table is listed, and why does entry 1 lead to a pipe?

## References

* `man 5 proc_pid_fd`
* `man 1 bash`, under *Pipelines*, *Special Parameters* (for `$!`) and `jobs`
