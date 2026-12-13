# Exercise 01: Write a Compressed Log

**Tools:** GCC, Make, gzip, zcat, cmp

**Directory**: `01-popen-gzip/`

## Goal

Write the output of your program through `gzip`, so that it is stored compressed.
After this exercise you will be able to send data to another program with `popen()`.

## Background

Logs and backups are large, and they are usually stored compressed.
A program does not need a compression library for that: it can run `gzip` and write to it.

`gzip -c` reads from its standard input and writes the compressed data to its standard output.
In a shell you would store that output in a file with `>`:

```console
./compress | gzip -c > log.gz
```

`popen()` with the mode `"w"` gives you the other side of this picture.
It starts a command and returns a `FILE *`.
What you write to that `FILE *` is what the command reads on its standard input.

```c
FILE *popen(const char *command, const char *type);
int pclose(FILE *stream);
```

`popen()` does not run the command directly.
It starts a shell (`sh -c`) and gives it the command line, so you can use `>` in the line, and the shell does the redirection for you.

`pclose()` closes the pipe and waits for the command to end.
When the pipe is closed, the command sees the end of its input.

## Your Task

Open `compress.c` and complete the four TODOs.
`write_log()` is given: it writes the lines of a log to a `FILE *`.

1. **Build the command line** in a buffer.
1. **Start the command** with `popen()`, for writing.
1. **Write the log** to it.
1. **Close** with `pclose()`, and check the status.

## Build & Run

```console
make
./compress > plain.log
./compress log.gz
```

## Check Your Work

* `log.gz` is a complete gzip file (`gzip -t log.gz` prints nothing), and it holds the log: `zcat log.gz | cmp - plain.log`.
* Compare the sizes of `plain.log` and `log.gz`.
* Move the call to `print_size()` before `pclose()` and run the program a few times.
  Explain the size it prints now, then move the call back.
* Run `./compress /no/such/directory/log.gz` and print the exit status with `echo $?`.
  Find out which program printed the message, and what ended your program.
* Run `./compress "my log.gz"` and look at the files in the directory.
  Explain what the shell did with the line you gave it.
* Run `strace -f -e trace=execve ./compress log.gz` and count the programs that were started.
* Discuss with the teaching assistant: the redirection to `log.gz` is not in your code.
  Which process opened the file?
