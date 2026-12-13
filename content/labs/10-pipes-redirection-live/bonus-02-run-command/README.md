# Bonus 02: Run a Command Without a Shell

**Tools:** GCC, Make, wc, strace

**Directory**: `bonus-02-run-command/`

## Goal

Write `run_command()`, which does what `popen()` does without starting a shell.
After this exercise you will be able to run a command safely when a part of it, such as a file name, comes from outside your program.

## Background

`popen()` takes a command line and gives it to a shell.
The shell cuts the line into words and gives meaning to characters such as space, `;`, `>` and `$`.

That is useful when you write the line yourself.
It is a problem when you build the line from data: a file name with a space becomes two arguments, and a file name with a `;` in it becomes two commands.
Many security problems in real programs come from this.

The fix is to not use a shell.
`execvp()` takes the arguments as an array, one string for each argument, and no one cuts or interprets them:

```c
char *const command[] = { "wc", "-l", "--", name, NULL };
```

The two functions to write are in `run_command.h`:

```c
int run_command(char *const argv[], const char *mode, pid_t *pid);
int wait_command(int fd, pid_t pid);
```

`run_command()` returns a file descriptor: with the mode `"r"` you read what the command prints, with `"w"` you write what the command reads.
A pipe carries data one way, so it is one or the other.
`wait_command()` closes the descriptor, waits for the command and returns its exit status.

Three programs that use them are given: `lines_run.c` counts the lines of a file with `wc -l`, `lines_popen.c` does the same with `popen()`, and `shout.c` writes its arguments to `tr`.

## Your Task

Open `run_command.c` and complete the five TODOs.
The second demo has all the calls you need.

1. **Check the mode and create the pipe.**
1. **Create the child.**
1. **In the child**, connect the right end to descriptor 0 or 1, and run the command.
1. **In the parent**, close the child's end and return the other one.
1. **Write `wait_command()`.**

## Build & Run

```console
make
./lines_run run_command.c
./shout hello pipes
```

## Check Your Work

* `./lines_run` prints the same number as `wc -l` for a few files.
* Make a file with a space in its name (`seq 1 7 > "my notes.txt"`), and give it to `./lines_run` and to `./lines_popen`.
* Make a file with a command in its name (`seq 1 3 > "x; echo hacked"`), and give it to both programs.
  Read the output of `./lines_popen` carefully, and say what ran.
* `./lines_run /no/such/file` prints an error and has a non-zero exit status.
* Run `strace -f -e trace=execve ./lines_run run_command.c` and the same for `./lines_popen`, and count the programs that were started.
* `./shout` ends.
  If it does not, check the order of the two calls in `wait_command()`.
* Discuss with the teaching assistant: with `run_command()` you cannot write `"wc -l < file"`.
  What would you have to do to send a file to the standard input of the command?
