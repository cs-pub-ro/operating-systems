# Demo: One Program, Three Channels

A program that reads four bytes from its standard input, goes back to the beginning, and reads four bytes again, run on a file, on a pipe and on a terminal.

## Goal

See the difference between a block channel and a stream channel in the two things that tell them apart: whether a seek works, and whether the same data can be read twice.

## Background

A **block channel** leads to data that stays and has positions: a regular file, a directory, a disk.
A **stream channel** carries data that passes, in order and once: a pipe, a FIFO, a socket, a terminal.

`seek` works on descriptor 0, whatever that leads to, and the shell decides what that is.

| Command | Descriptor 0 leads to |
| --- | --- |
| `./seek < digits.txt` | the file `digits.txt` |
| `cat digits.txt \| ./seek` | a pipe, with `cat` at the other end |
| `./seek` | the terminal |

`digits.txt` holds `0123456789abcdef` and a newline, 17 bytes.

The program asks `fstat()` what kind of thing descriptor 0 leads to, and what size it reports.
Then it calls `read()`, `lseek()` to position 0, and `read()` again, and prints each call with its result.

## Build and run

```console
make
./seek < digits.txt
cat digits.txt | ./seek
./seek                # then type abcdefgh and ENTER
```

## Results and explanations

```text
$ ./seek < digits.txt
descriptor 0 leads to a regular file, of size 17
read(0, buffer, 4) = 4: "0123"
lseek(0, 0, SEEK_SET) = 0
read(0, buffer, 4) = 4: "0123"
```

A file has positions.
The first read moved the file pointer to 4, the seek moved it back to 0, and the second read got the first four bytes again.
They were there to be read again because reading a file takes nothing away from it.

```text
$ cat digits.txt | ./seek
descriptor 0 leads to a pipe or a FIFO, of size 0
read(0, buffer, 4) = 4: "0123"
lseek(0, 0, SEEK_SET) refused: Illegal seek
read(0, buffer, 4) = 4: "4567"
```

The same 17 bytes, arriving through a pipe.
`lseek()` fails with `ESPIPE`, *illegal seek*, an error named after this very case.
The second read gets `4567`: the first four bytes left the pipe when they were read, and what is at the front now is what came after them.

The size is reported as 0.
A pipe has no size: `cat` could have gone on writing for an hour.

```text
$ ./seek
abcdefgh
descriptor 0 leads to a character device, of size 0
read(0, buffer, 4) = 4: "abcd"
lseek(0, 0, SEEK_SET) refused: Illegal seek
read(0, buffer, 4) = 4: "efgh"
```

A terminal behaves as the pipe does.
It is a device, and a stream channel all the same: what was typed is handed over once, in the order it was typed.

| | File | Pipe | Terminal |
| --- | --- | --- | --- |
| `fstat()` says | regular file, 17 bytes | pipe, size 0 | character device, size 0 |
| `lseek()` | works | `ESPIPE` | `ESPIPE` |
| second `read()` | the same bytes | the next bytes | the next bytes |
| kind of channel | block | stream | stream |

The program has one `main()` and no `if` about the kind of channel, apart from the line that prints it.
The calls are the same; what they do belongs to the channel.

## Going further

* Run `./seek < /dev/zero` and `./seek < /dev/null`.
  Both are character devices; what does each do with the seek, and with the reads?
* Run `./seek <<< "0123456789"`.
  What does descriptor 0 lead to, and what does that tell you about how the shell implements `<<<`?
* With `sudo`, run `./seek < /dev/sda` (or the name of your disk, from `lsblk`).
  Which kind of channel is it, and why is the size still reported as 0?
* Why can `tail -n 3 file` be fast on a huge file, when `cat file | tail -n 3` has to read all of it?

## References

* `man 2 lseek`, under `ESPIPE`
* `man 2 fstat`, `man 7 inode`, for the file types
* `man 7 pipe`
