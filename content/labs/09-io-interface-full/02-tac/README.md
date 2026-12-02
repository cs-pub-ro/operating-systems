# Exercise 02: The Lines of a File, Last to First

**Tools:** GCC, Make, tac, cmp, strace

**Directory**: `02-tac/`

## Goal

Reference implementation of `tac`: the size of the file from its file pointer, the whole file in one buffer, and a walk backwards over the newlines.
Session 03 used the same program to choose a buffer; here the subject is everything around the buffer.

## Background

Nothing can be printed until the last line has been found, and the last line is at the far end of the file.
The program therefore holds the whole file in memory, and to ask for that memory it needs the size of the file before it reads anything.

A `FILE` has no "size" function.
It has a file pointer, `fseek()` to move it and `ftell()` to read it, and the size is the position of the end:

```C
fseek(in, 0, SEEK_END);		/* zero bytes from the end: the end */
size = ftell(in);		/* where is that, from the start?   */
fseek(in, 0, SEEK_SET);		/* back, or there is nothing to read */
```

The walk itself works on memory.
A line starts at offset 0 and after every newline, except after a newline that is the last byte of the file: that one ends the last line and starts nothing.

Files:

* `tac.c` - the solution.
* `test.sh` - the program against `tac`, on eight files, and the two inputs it has to refuse.

## Build & Run

```console
make
seq 1 5 > numbers.txt
./tac numbers.txt
```

```text
5
4
3
2
1
```

## Results and Explanations

### TODO 2 — the size

```C
if (fseek(in, 0, SEEK_END) < 0) {
	perror("fseek");
	goto fail_in;
}
size = ftell(in);
if (size < 0) {
	perror("ftell");
	goto fail_in;
}

if (size == 0) {
	fclose(in);
	return 0;
}

if (fseek(in, 0, SEEK_SET) < 0) {
	perror("fseek");
	goto fail_in;
}
```

Neither call reads anything.
The third one is the one that gets forgotten: with the file pointer left at the end, the `fread()` that follows returns 0, and the program prints nothing and may not even say why.

An empty file is dealt with here, before the buffer: it has no lines, `malloc(0)` is allowed to return `NULL`, and a program that treats that `NULL` as a failure would refuse a perfectly good file.

### TODO 3 — all of it

```C
text = malloc(size);
if (text == NULL) {
	perror("malloc");
	goto fail_in;
}

if (fread(text, 1, size, in) != (size_t) size) {
	if (ferror(in))
		perror("fread");
	else
		fprintf(stderr, "%s: shorter than its size said\n", argv[1]);
	goto fail_text;
}
```

One call, for as many bytes as the file has.
There is no loop, because `fread()` loops inside: it returns less than it was asked for only at the end of the file or on an error, and here either means the size was wrong.
That can happen: the file is not locked, and another program may shorten it between the `ftell()` and the `fread()`.

### TODO 4 — the walk

```C
end = size;
for (i = size - 1; i > 0; i--) {
	if (text[i - 1] != '\n')
		continue;
	if (fwrite(text + i, 1, end - i, stdout) != (size_t) (end - i))
		goto fail_write;
	end = i;
}

if (fwrite(text, 1, end, stdout) != (size_t) end)
	goto fail_write;
```

`i` is a candidate for the start of a line, and it is one when the byte before it is a newline.
The line then runs from `i` to `end`, where the line printed before it started.
The loop starts at `size - 1`, not at `size`: a newline in the very last byte is followed by no line.
What is left when the loop ends is the first line of the file, from 0 to `end`.

`fwrite()` and not `printf("%s")`: the lines are pieces of one buffer, and none of them ends in a NUL.

A file whose last line has no newline shows that the program moves bytes and does not understand lines:

```console
printf 'first\nsecond' | tee no-newline.txt | xxd
./tac no-newline.txt | xxd
```

```text
00000000: 6669 7273 740a 7365 636f 6e64            first.second
00000000: 7365 636f 6e64 6669 7273 740a            secondfirst.
```

`second` has no newline, so nothing separates it from what is printed after it.
`tac` gives exactly the same, and "the same as `tac`" is the specification.

### What the kernel is asked

```console
seq 1 5000000 > big.txt
strace -c -e trace=read,write,lseek ./tac big.txt > /dev/null
```

| Call | Count |
| --- | --- |
| `read` | 4 |
| `lseek` | 2 |
| `write` | 9,495 |

The file is 38,888,896 bytes, and one `read` of 38,887,424 bytes brought nearly all of it in: a request far larger than the library's buffer goes straight to the kernel, into the program's own memory.
The last 1,472 bytes, what is left after the last whole block of 4,096, come through the library's buffer, and are read twice: once when the program seeks to the end, and once at the end of the big read.
The fourth `read` is the loader's.
The five million calls to `fwrite()` became 9,495 writes of 4,096 bytes: the buffer of `stdout` at work.

### What cannot be reversed this way

```console
seq 1 10 | ./tac /dev/stdin
```

```text
fseek: Illegal seek
```

A pipe has no size and no positions: its data passes once and is gone.
The program finds out at the first `fseek()`, and says so, which is the reason every one of these calls is checked.

`tac` itself handles the pipe.
It cannot ask for the size, so it reads until the pipe ends, into a buffer that it grows as it goes, or into a temporary file, and then works on that.
`FURTHER.md` does it with `realloc()`.

## References

* `man 3 fseek`, `man 3 ftell`, `man 3 fread`
* `man 1 tac`
* Session 03, `04-reverse-lines`: the same walk, on a buffer from `mmap()`.
