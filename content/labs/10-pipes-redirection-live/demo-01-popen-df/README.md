# Demo 01: Read the Output of a Command

**Directory**: `demo-01-popen-df/`

A program often needs an answer that another program already knows how to give.
`df -P` knows how full every file system is, so a monitoring script does not work that out again: it runs `df` and reads what `df` prints.
The program in this directory does the same from C, and prints the fullest file system.

The code that reads the lines of `df -P` is already written: `read_usage()`, in `usage.c`.
It reads from a `FILE *` and does not care what is at the other end.
As given, `df_popen.c` passes it the standard input, so the program works when the shell connects the two:

```console
make
df -P | ./df_popen
```

With the teaching assistant, you will fill in the three TODOs of `df_popen.c`, so that the program starts `df` itself with `popen()`, and finds out with `pclose()` whether the command worked:

```console
./df_popen
./df_popen "df -P /home /tmp"
./df_popen "dff -P"
strace -f -e trace=execve ./df_popen
```

The question to think about afterwards: for the misspelled command `dff`, `popen()` did not fail.
Which program printed the *not found* message, and how did your program learn that something went wrong?
