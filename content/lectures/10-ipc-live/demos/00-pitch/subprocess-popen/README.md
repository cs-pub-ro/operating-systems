# Demo: One Line of Python, Two Processes

`run_grep_input.py` runs `grep a`, sends it three lines and prints the ones that come back.
Read the `Popen()` line before running it.
Two terminals.

## Run

```console
python3 run_grep_input.py                         # first terminal; it waits for ENTER
pgrep -f run_grep                                 # second terminal: the PID of python3
ps -o pid,stat,cmd --ppid <PID of python3>        # its child
lsof -p <PID of python3> -a -d 0-1023
lsof -p <PID of grep> -a -d 0-1023
```

`run_grep.py` is the same with one pipe: `grep` reads a file and only its output comes back.

## Ask

* Which process searched the text?
* How did three lines get from one address space to another?
* Match the `NODE` column of the two listings. How many pipes are there, and which way does each go?
* `grep` has pipes at 0 and 1. Did `grep` open them?
