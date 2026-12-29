# Instructor Notes: The Time for Several Clients

## Purpose

A thread for each connection, and the three things that go wrong with it: the argument of the thread, `SIGPIPE`, and the threads that are never released.
Exercises 02 and 03 repeat the pattern, so the demo should leave the reasons clear.

## Sequencing

About fifteen minutes.

1. The skeleton as given: one client gets the time, a second one gets nothing until the first leaves.
1. End the first client with Ctrl+C.
   The server dies; `echo $?` in its terminal gives 141, and the shell prints *Broken pipe*.
   Ask why, with the answer from session 10.
1. TODOs 1 to 4: two clients at once.
   `ls /proc/$(pgrep time_threads)/task` while they are connected.
1. End a client: the server dies again.
   TODO 5, and the same: the thread prints *Broken pipe*, the server goes on.
1. The question of the README: why `malloc()`.
   If there is time, show the race (below).

## Points to make

* **The argument of a thread is read later**, when the thread runs, not when `pthread_create()` returns.
* **`SIGPIPE` ends the process, not the thread.**
  In a server, one client leaving takes down every other client.
* **A thread that is not joined has to be detached**, or its stack stays.
* **A thread that only sends finds out late**: the first `send()` after the client has gone succeeds.

## Things students get wrong

* **`&fd` as the argument.**
  It works in a demo with one client at a time, which is why it survives into exercise 02.
* **`free()` in `main()`** right after `pthread_create()`: the thread reads freed memory.
* **`perror()` after `pthread_create()`**: it returns the error, and does not set `errno`.
* **`signal(SIGPIPE, SIG_IGN)`** instead of the flag: correct too, and worth accepting; it is one line for the whole process.

## Showing the race

With `&fd` in place of the `malloc()`:

```console
./time_threads &
kill -STOP %1
for i in 1 2 3; do (timeout 3 nc localhost 5000 > out$i.txt &); done
kill -CONT %1
wc -l out*.txt
```

The three connections wait in the queue, and `accept()` returns them one after another when the server resumes, before the threads read `fd`.

## Verified reference values

| Fact | Value |
| --- | --- |
| Two clients connected | 3 threads |
| A client leaves, with `MSG_NOSIGNAL` | `[thread] socket 4: Broken pipe`, one or two seconds later |
| `strace` after the client leaves | one `sendto` returns 20, the next fails with `EPIPE` |
| A client leaves, without `MSG_NOSIGNAL` | the server ends with status 141; the other clients get end of file |
| With `&fd`, three connections accepted in a row | threads on sockets 5, 6, 6 on one run, and 6, 6, 6 on others; the client of socket 4 gets nothing |
| `make test` | six checks, `PASSED` |

## Practical notes

* `pgrep time_threads` returns several numbers if students started the server twice.
* `ls /proc/<pid>/task` counts the threads that run; a thread that has ended and was not detached is no longer listed, but its stack is still mapped.
