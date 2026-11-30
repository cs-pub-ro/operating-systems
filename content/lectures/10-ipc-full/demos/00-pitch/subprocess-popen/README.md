# Demo: One Line of Python, Two Processes

Two Python programs that run `grep` as a separate process and talk to it.

## Goal

See that running another program and exchanging data with it takes one line of a library, and that what the line sets up is a pipe for each direction.

## Background

[`subprocess.Popen()`](https://docs.python.org/3/library/subprocess.html#subprocess.Popen) starts a program as a new process.
With `stdout=subprocess.PIPE`, the standard output of the new process is connected to a pipe whose other end the Python program can read, as `proc.stdout`.
With `stdin=subprocess.PIPE`, its standard input is connected to a second pipe that the Python program can write, as `proc.stdin`.

The C library has had the same thing since the 1970s, as [`popen()`](https://man7.org/linux/man-pages/man3/popen.3.html), and every language has a version of it.

| Program | What it does |
| --- | --- |
| `run_grep.py` | runs `grep a /etc/passwd`, reads its output through a pipe, and counts the lines |
| `run_grep_input.py` | runs `grep a` with no file, sends it three lines through one pipe, and reads the matching ones through another |

Both stop and wait for ENTER, so that the processes can be looked at from a second terminal.

## Run

There is nothing to build.
Two terminals; the commands of the second are run while the program waits.

```console
python3 run_grep_input.py                         # first terminal
pgrep -f run_grep                                 # second terminal: the PID of python3
ps -o pid,stat,cmd --ppid <PID of python3>        # its child
lsof -p <PID of python3> -a -d 0-1023
lsof -p <PID of grep> -a -d 0-1023
```

Then the same for `run_grep.py`.

## Results and explanations

### Two pipes

```text
$ python3 run_grep_input.py
Three lines sent to grep. Press ENTER to continue ...
grep sent back: gimme banners
grep sent back: leave now
```

Python sent `gimme banners`, `leave now` and `never return`, and `grep a` sent back the two with an `a` in them.

From the second terminal, while the program waits:

```text
$ lsof -p 779496 -a -d 0-1023
COMMAND    PID    USER   FD   TYPE DEVICE SIZE/OFF    NODE NAME
python3 779496 student    0u   CHR  136,1      0t0       4 /dev/pts/1
python3 779496 student    1u   CHR  136,1      0t0       4 /dev/pts/1
python3 779496 student    2u   CHR  136,1      0t0       4 /dev/pts/1
python3 779496 student    4w  FIFO   0,15      0t0 1886557 pipe
python3 779496 student    5r  FIFO   0,15      0t0 1886558 pipe
$ lsof -p 779498 -a -d 0-1023
COMMAND    PID    USER   FD   TYPE DEVICE SIZE/OFF    NODE NAME
grep    779498 student    0r  FIFO   0,15      0t0 1886557 pipe
grep    779498 student    1w  FIFO   0,15      0t0 1886558 pipe
grep    779498 student    2u   CHR  136,1      0t0       4 /dev/pts/1
```

The `NODE` column identifies a pipe, and the letter after the descriptor says how it is open: `r` for reading, `w` for writing.

| Pipe | Written by | Read by |
| --- | --- | --- |
| 1886557 | Python, descriptor 4 | `grep`, descriptor 0 |
| 1886558 | `grep`, descriptor 1 | Python, descriptor 5 |

A pipe carries data one way, so a conversation takes two.

`grep` has the pipes at 0 and 1, its standard input and standard output.
It is the `grep` of every other day: it reads descriptor 0 and writes descriptor 1, and it cannot tell that there is a Python program at the other end of both and not a keyboard and a screen.
Its descriptor 2 still leads to the terminal, because nobody asked for it to be changed, so its error messages would appear on the screen.

Python has them at 4 and 5.
Its own 0, 1 and 2 are untouched.

Part 05 of the lecture shows what `Popen()` did to get there: two calls to `pipe()`, a new process, `dup2()` in that process to put the pipe ends at 0 and 1, and `exec()` of `grep`.

### One pipe, and a process that is gone

```text
$ python3 run_grep.py
grep sent back 42 lines of /etc/passwd with an 'a' in them
Press ENTER to continue ...
```

```text
$ ps -o pid,stat,cmd --ppid 779472
    PID STAT CMD
 779474 Z    [grep] <defunct>
$ lsof -p 779472 -a -d 0-1023
COMMAND    PID    USER   FD   TYPE DEVICE SIZE/OFF    NODE NAME
python3 779472 student    0u   CHR  136,1      0t0       4 /dev/pts/1
python3 779472 student    1u   CHR  136,1      0t0       4 /dev/pts/1
python3 779472 student    2u   CHR  136,1      0t0       4 /dev/pts/1
python3 779472 student    3r  FIFO   0,15      0t0 1889926 pipe
```

This `grep` was given a file to read, so one pipe was enough, for its output.
By the time the program asks for ENTER, `grep` has read the file, written its 42 lines and ended.
It is a zombie, state `Z` and the `<defunct>` of lecture 06, until Python collects it, and it has no descriptors left.

Python's end of the pipe is still open, and the lines were read after `grep` wrote them: the data was in the pipe, in the kernel, and did not depend on the process that put it there.

## Going further

* In `run_grep_input.py`, the comment says that closing `proc.stdin` tells `grep` there is nothing more to read.
  Remove that line and run the program.
  What happens, and which process is waiting for which?
* Add `stderr=subprocess.PIPE` to the `Popen()` call and list the descriptors again.
  How many pipes are there now?
* Replace `["grep", "a"]` with `["sort"]`.
  Why does `sort` print nothing until its input is closed, when `grep` could have answered line by line?
* Run `strace -f -e trace=pipe2,clone,clone3,vfork,dup2,execve python3 run_grep_input.py`, and come back to the output after part 05 of the lecture.

## References

* The Python [`subprocess`](https://docs.python.org/3/library/subprocess.html) module
* `man 3 popen`, `man 2 pipe`, `man 7 pipe`
* Kerrisk, *The Linux Programming Interface*, section 44.5, *Talking to a shell command via a pipe: `popen()`*
