# Exercise 01: A Hex Dump

**Tools:** GCC, Make, xxd

**Directory**: `01-xxd/`

## Goal

Write `my_xxd`, a hex dump that prints any file, text or binary, in the same format as `xxd`.
You will learn to read a file in blocks of a fixed size whatever `read()` returns, and you will have a tool for looking at the bytes of files for the rest of the course.

## Background

Most bytes in a file are not printable characters.
`xxd` shows every byte as two hex digits, 16 bytes per line:

```text
00000000: 4865 6c6c 6f2c 2077 6f72 6c64 210a       Hello, world!.
```

Each line starts with the offset of its first byte, in hex.
The 16 bytes follow in groups of two, then the same bytes as characters, with a `.` for every byte that is not printable ASCII; the `0a` at the end is the newline.
The last line of a file is usually shorter, but its characters start in the same column as on the other lines.

`my_xxd.c` opens the file, or uses standard input if no file is given, and contains the main loop: read 16 bytes, print a line, add the number of bytes read to the offset.
You write the reading and the printing.

`read(fd, buf, 16)` returns at most 16 bytes, as many as are available.
A file on disk almost always has 16 bytes available until its end.
A pipe or a terminal returns the bytes that have arrived, which can be 3 bytes in the middle of the input.
A program that prints one line per `read()` then prints a short line in the middle of the dump.

## Your Task

Open `my_xxd.c` and complete the two TODOs.

1. **`read_full()`** — read exactly `count` bytes, calling `read()` again for the missing bytes, and return fewer only at the end of the input.
1. **`print_line()`** — print one line in the format of `xxd`, including a short last line.

## Build & Run

```console
make
./my_xxd my_xxd.c | head
echo 'Hello, world!' | ./my_xxd
```

## Check Your Work

* The output must be identical to `xxd`'s, byte for byte.
  Compare the two with a program, not by reading them: `diff <(./my_xxd file) <(xxd file)` prints nothing when they are the same.
* Try files of 0, 1, 15, 16, 17 and 33 bytes (`head -c 17 /dev/urandom > f17`), a text file, and an executable such as `./my_xxd`.
  Before each run, predict how many lines the dump has and in which column the characters of the last line start.
* Give it a pipe that delivers the bytes in parts: `(printf abc; sleep 1; printf def) | ./my_xxd`.
  Run the same command with `xxd`, and explain what a version without `read_full()` would print.
* Run `strace -c ./my_xxd big.txt > /dev/null` on a large file (`seq 1 1000000 > big.txt`) and count the `read()` calls.
  Explain what determines that number, and how you could reduce it without changing the output.
* Dump the `Makefile` and find its tabs and newlines in the hex.
  Then create a file with Windows line endings, `printf 'one\r\ntwo\r\n' > crlf.txt`, dump it, and describe the difference.
