# Instructor Notes: Session 10 — Pipes and Redirection

Notes for preparing and running the session.
Per-task notes are in `INSTRUCTOR.md` inside each task directory.

## Shape of the session

Two demos, four core exercises, two bonuses.
These are ordinary programming exercises, checked against the system's own tools.
Each task is something real programs do: capture the output of a tool, compress what they write, keep a log of a command, drive a helper.

The demos and the core exercises are sized to fit in 80 to 90 minutes.
To keep to that, the skeletons are fuller than those of session 09: everything that is not about pipes and redirection is given.

## The through-line

1. **`demo-01-popen-df`** — `popen()` and `pclose()`; a command that fails while `popen()` succeeds.
1. **`demo-02-pipe-df`** — `pipe()`, `fork()`, `dup2()`, `exec()`; the `close()` in the parent; `/proc/<pid>/fd`.
1. **`01-popen-gzip`** — `popen()` in write mode; where the bytes are; `SIGPIPE`.
1. **`02-tee`** — a filter: short reads, partial writes, a pipeline that shuts down from its end.
1. **`03-redirect`** — `dup2()` onto a file before `exec()`; the exit status; one open file or two.
1. **`04-bc-largest`** — two pipes and a conversation; the flush; the end that is left open.
1. **`bonus-01-nohup`** — `isatty()`, `O_APPEND`, `SIGHUP` ignored, no `fork()`.
1. **`bonus-02-run-command`** — no shell; an argument array; command injection.

## Timing and pacing

Estimates, for a group that finished session 09's core exercises:

| Task | Minutes |
| --- | --- |
| `demo-01-popen-df` | 8 |
| `demo-02-pipe-df` | 15 |
| `01-popen-gzip` | 10 |
| `02-tee` | 15 |
| `03-redirect` | 15 |
| `04-bc-largest` | 25 |

That is 88 minutes, with no slack, so the demos must not run over.
The first demo is three TODOs in a program that already works; resist explaining `usage.c`.
The second demo is the one to protect: run the hang live.

What to cut for a slow group, in this order:

1. The `strace` comparison at the end of the second demo.
1. The checks of `02-tee` after the first three.
1. `02-tee` altogether: tell the group to go from `01-popen-gzip` to `03-redirect`, and leave `tee` for home.
   It is the one core exercise that the others do not build on.

Do not cut `04-bc-largest`.
A group that has forty minutes left after the demos should do `03-redirect` and `04-bc-largest`.

The bonuses are independent of each other.
`bonus-01-nohup` starts from the student's own `03-redirect`.

## The skeletons give different things

Five tasks create a child with its descriptors rewired, and the skeletons are arranged so that students do not write the same lines five times.

| Task | Given | Left to write |
| --- | --- | --- |
| `demo-02-pipe-df` | reading, `waitpid()`, the report | `pipe()`, `fork()`, the child, one `close()` |
| `03-redirect` | `fork()`, `waitpid()` | the child: `open()`, `dup2()` twice, `exec()`; the exit status |
| `04-bc-largest` | the formulas and the conversation | two pipes, the child, the closing of eight descriptors, the end |
| `bonus-01-nohup` | the argument check | all of it, from their own `03-redirect`, with no `fork()` |
| `bonus-02-run-command` | three programs that call it | the function, for both directions |

Every skeleton builds without warnings and runs.
The two demos work as given behind a shell pipe (`df -P | ./df_popen`), which is the starting point of the session: the same reader, with the pipe made by the shell and then by the program.

## Three checks that come back

They are named on the live session page, and are worth asking for at every desk.

* **`ls -l /proc/<pid>/fd`.**
  The answer to every "why does it hang" in this session is a descriptor that should not be in that listing.
* **`strace -f`**, with `-e trace=` to keep it readable.
* **A command that does not exist.**
  The child has to end with `_exit(127)`; a child that returns into the parent's code is the bug to look for.

## The bugs the session is built around

* **The status of `pclose()` not checked** — the program goes on with an empty output.
* **The parent keeps the write end** (`demo-02-pipe-df`) — the `read()` never returns 0.
* **`fclose()` on a `popen()` stream**, or the file used before `pclose()` — a compressed file that is not finished.
* **A writer whose reader is gone** (`01-popen-gzip`, `02-tee`) — ended by `SIGPIPE`, exit status 141, no message.
* **Waiting for the buffer to fill** (`02-tee`) — nothing on the screen until the command ends.
* **The redirection done in the parent** (`03-redirect`) — the launcher's own output is redirected too.
* **The file opened twice** (`03-redirect`) — two file pointers, half of the output overwritten.
* **"The order of the lines is wrong"** (`03-redirect`) — it is the buffering of the command, not the redirection.
* **No `fflush()`** (`04-bc-largest`) — both processes wait.
* **The child keeps the write end of its own input** (`04-bc-largest`) — `bc` never sees the end.
* **`waitpid()` before the `close()`** (`04-bc-largest`, `bonus-02-run-command`) — the same.
* **No `_exit()` after a failed `exec()`** — two copies of the parent.
* **A file name pasted into a command line** (`bonus-02-run-command`) — a part of the name is run as a command.

## Demonstrations worth the time

* **`df -P | ./df_popen`, then `./df_popen`.**
  The same answer; ask who made the pipe each time.
* **`./df_popen "dff -P"`** before the status check is written.
* **The second demo without the parent's `close()`**, left hanging, and `ls -l /proc/$(pgrep -n df_pipe)/fd` from a second terminal.
* **`./redirect out.log ./noisy` with the file opened twice**: three lines where six were written.
* **`yes | ./tee out.txt | head -1`, then `echo "${PIPESTATUS[@]}"`**: `141 141 0`.
* **`./lines_popen "x; echo hacked"`**, for whoever reaches the last bonus, and for everybody at the end if there are two minutes left.

## Verified reference values

Measured on Ubuntu 25.04, gcc 14.2, glibc 2.41, Linux 6.14, x86-64, with `dash` as `/bin/sh`, GNU `bc` 1.07.1 and `gzip` 1.13.

| Fact | Value |
| --- | --- |
| `./df_popen "dff -P"` | `sh: 1: dff: not found`, status 127 reported |
| `pclose()` for a command that does `exit 3` | 768 |
| `execve` calls: `df_popen` / `df_pipe` | 3 / 2 |
| `df_pipe` without the parent's `close()` | no output, no end |
| The log of `01-popen-gzip` | 200,000 lines, 13,343,963 bytes; 2,109,344 bytes compressed |
| Its size before `pclose()` | 1,835,008 bytes |
| `./compress /no/such/directory/log.gz` | the shell's message, exit status 141 |
| `yes \| ./tee out.txt \| head -1` | `PIPESTATUS` is `141 141 0` |
| `./redirect out.log ./noisy` | 216 bytes: lines 2, 4, 6, then 1, 3, 5 |
| The same with the file opened twice | 108 bytes: lines 1, 3, 5 |
| `./largest` | the largest is `1000000 / 13`, 76923.0769 |
| `./largest` without `fflush()` | no output, no end |
| `./largest` with `to_bc[1]` left open in the child | all the output, then no end |
| `./lines_popen "x; echo hacked"` | `0 lines (wc printed: hacked)`, exit status 0 |

## Practical notes

* **`bc` is not installed everywhere.**
  It is in the VM's package list and in `check-prerequisites.sh`; on a student's own machine it may be missing.
* **`/bin/sh` is `dash` on Ubuntu.**
  The messages for a command that is not found, and the exit status of a failed redirection, are `dash`'s; `bash` words them differently.
* **`PIPESTATUS` and `&>` are `bash`.**
  Students who use `zsh` have `pipestatus`, in lower case.
* **Programs that hang.**
  Ctrl+C ends a foreground program and its children.
  After a hang in the background, `pgrep bc` and `pgrep df_pipe` find what was left.
* **Two terminals.**
  Looking at `/proc/<pid>/fd` of a program that hangs needs a second terminal, or a second SSH session into the VM.
* **File names made in the last bonus** (`my notes.txt`, `x; echo hacked`) need quotes to be removed.
* **Session 06 built a small shell, and the minishell assignment asks for `>` and `|` in one.**
  Students will ask whether `03-redirect` and `04-bc-largest` "are the assignment".
  They are the calls it needs; the pipeline between two commands is theirs to write.
