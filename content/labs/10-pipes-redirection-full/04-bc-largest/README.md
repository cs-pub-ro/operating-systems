# Exercise 04: Talk to a Calculator

**Tools:** GCC, Make, bc, strace

**Directory**: `04-bc-largest/`

## Goal

Reference implementation of a program that keeps one `bc` process running, sends it formulas, reads each result, and prints the formula with the largest value.
It is a conversation between two processes, over two pipes.

## Background

Programs that answer requests on their standard input are used as helpers: `bc`, a spell checker, a database client, `git cat-file --batch`.
The caller starts the helper once and talks to it.

A pipe carries bytes one way.
Requests go down one pipe and answers come back on another:

```text
              to_bc                    from_bc
 parent  --------------->  bc  --------------->  parent
 writes formulas      reads 0, writes 1      reads results
```

Files:

* `largest.c` - the solution.
* `test.sh` - every result against `bc` run from the shell, the formula picked, and a time limit.

## Build & Run

```console
make
./largest
```

```text
2^16 - 1             = 65535.0000
sqrt(2) * 50000      = 70710.6781
4 * a(1) * 20000     = 62831.8531
e(11)                = 59874.1417
1000000 / 13         = 76923.0769
17 * 23 * 191        = 74681.0000
s(1) * 90000         = 75732.3886
l(10) ^ 13           = 51145.0907
the largest: 1000000 / 13
```

## Results and Explanations

### TODO 1 and 2: two pipes, one child

```C
if (pipe(to_bc) < 0) {
	perror("pipe");
	return -1;
}
if (pipe(from_bc) < 0) {
	perror("pipe");
	close(to_bc[0]);
	close(to_bc[1]);
	return -1;
}

pid = fork();
```

Four descriptors, and after the `fork()` each process has all four.

### TODO 3: the child

```C
if (dup2(to_bc[0], STDIN_FILENO) < 0 ||
    dup2(from_bc[1], STDOUT_FILENO) < 0) {
	perror("dup2");
	_exit(127);
}

close(to_bc[0]);
close(to_bc[1]);
close(from_bc[0]);
close(from_bc[1]);

execlp("bc", "bc", "-l", (char *) NULL);

perror("bc");
_exit(127);
```

Two `dup2()` calls put the ends where `bc` looks for them, and then all four of the original descriptors are closed.
Two of them were copied to 0 and 1 and are not needed twice.
The other two are the parent's ends, and the child has no use for them.

`-l` loads the math library of `bc`, for `a()`, `e()`, `s()` and `l()`.

### TODO 4: the parent

```C
close(to_bc[0]);
close(from_bc[1]);

out = fdopen(to_bc[1], "w");
in = fdopen(from_bc[0], "r");
```

The parent closes the two ends that are the child's, and wraps its own two in `FILE`s, to have `fprintf()` and `fgets()`.

### The conversation

`ask_all()`, which is given, does this for each formula:

```C
fprintf(to_bc, "%s\n", formulas[i]);
fflush(to_bc);
fgets(line, sizeof(line), from_bc);
```

```console
strace -f -e trace=read,write ./largest
```

```text
[pid 7001] write(4, "2^16 - 1\n", 9)       = 9
[pid 7002] read(0, "2^16 - 1\n", 8192)    = 9
[pid 7002] write(1, "65535\n", 6)          = 6
[pid 7001] read(5, "65535\n", 4096)        = 6
```

(Shortened to one formula; the start of the two programs is left out.)

Four system calls for one question and its answer, in strict turns.
Each side sleeps in `read()` while the other works, and the kernel wakes it when there is something in the pipe.

### Without the `fflush()`

The program prints nothing and does not end.

`fprintf()` put the formula in the buffer of `to_bc`, in the memory of the parent.
A `FILE` on a pipe is buffered by block, so nothing is sent until 4,096 bytes have gathered, and the formula is nine.
The parent goes on to `fgets()` and waits for an answer.
`bc` waits, in `read()`, for a question.
Each process waits for the other, so neither continues.
This is a **deadlock**, and one missing call causes it.

Whenever two programs take turns over pipes, the writer has to flush at the end of its turn.

### One `close()` missing in the child

Without `close(to_bc[1])` in the child, the program prints all the results and the largest formula, and then does not end.

```console
ls -l /proc/$(pgrep -n bc)/fd
```

```text
lr-x------ 1 student student 64 Dec 14 10:41 0 -> 'pipe:[2017947]'
l-wx------ 1 student student 64 Dec 14 10:41 1 -> 'pipe:[2017948]'
lrwx------ 1 student student 64 Dec 14 10:41 2 -> /dev/pts/0
l-wx------ 1 student student 64 Dec 14 10:41 4 -> 'pipe:[2017947]'
```

Descriptors 0 and 4 lead to the same pipe.
`bc` reads its formulas from 0, and it holds, as 4, a write end of that very pipe, inherited through `fork()` and `exec()`.

The parent has finished and has closed its write end, and waits for `bc` to end.
`bc` ends when its input ends, and the input of a pipe ends when **no** write end is open.
One still is, in `bc` itself.
`bc` is waiting for a formula that only `bc` could send.

### TODO 5: the end

```C
fclose(out);
fclose(in);

waitpid(pid, &status, 0);
```

There is no "goodbye" message in the conversation.
Closing `out` closes the last write end of `to_bc`; the `read()` of `bc` returns 0, and `bc` exits.
The order matters: with the `waitpid()` first, the parent would wait for a process that waits for the parent.

### `bc` not found

With `"bcc"` in the place of `"bc"`:

```text
bcc: No such file or directory
no answer from bc for: 2^16 - 1
```

The first line is the child's `perror()`.
The second is the parent's: the child called `_exit(127)`, its descriptors were closed, and the parent's `fgets()` found the end of the results pipe before any result.
A child that did not exit there would go on as a second copy of the parent, asking formulas of a pipe that it also reads.

## References

* `man 2 pipe`, `man 7 pipe`
* `man 3 fdopen`, `man 3 fflush`
* `man 1 bc`
* Lecture 10, parts 03 and 04: who waits for whom, and when an end closes.
