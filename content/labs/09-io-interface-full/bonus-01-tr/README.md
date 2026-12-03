# Bonus 01: Translating Characters

**Tools:** GCC, Make

**Directory**: `bonus-01-tr/`

## Goal

Write `my_tr`, which copies its input to its output and replaces characters, as `tr SET1 SET2` does: `./my_tr a-z A-Z < file` prints the file in capitals.
You will learn to write a filter, a program that reads standard input, writes standard output and can be used anywhere in a pipeline.
You will also expand a short notation from the command line into the list of characters it stands for.

## Background

`tr` takes two sets of characters.
Every input character that is in the first set is replaced with the character at the same position in the second set; every other character is copied unchanged.

* A set can use short forms: `a-z` stands for the 26 lowercase letters, and `\n`, `\t` and `\\` stand for a newline, a tab and a backslash.
  A `-` at the start or at the end of a set stands for itself.
* If the second set is shorter, its last character is repeated: `tr abc x` turns all three letters into `x`.
  If it is longer, the extra characters are not used.
* If a character appears twice in the first set, its last appearance decides.

`tr` takes no file names: it always reads standard input, and the shell's `<` and `|` connect it to a file or to another program.

Files:

* `my_tr.c` — `next_char()`, which reads one character of a set and its escapes, is given; `expand_set()`, the table and the copy are the exercise.
* `test.sh` — compares the output with `tr`, under `LC_ALL=C`, for 13 pairs of sets on an input that contains all 256 byte values; translates a 2 MB input and translates it back; runs two `my_tr` in a pipeline; and checks the arguments the program must refuse.

## Build & Run

```console
make
echo 'Hello, world!' | ./my_tr a-z A-Z
```

```text
HELLO, WORLD!
```

## Results and Explanations

### TODO 1 — `expand_set()`

```C
while (*p != '\0') {
	first = next_char(&p);
	last = first;

	if (p[0] == '-' && p[1] != '\0') {
		p++;
		last = next_char(&p);
		if (last < first) {
			fprintf(stderr, "range '%c-%c' goes backwards\n", first, last);
			return -1;
		}
	}

	for (c = first; c <= last; c++) {
		if (n == SET_MAX) {
			fprintf(stderr, "set '%s' is too long\n", arg);
			return -1;
		}
		set[n++] = c;
	}
}
```

The function reads every character as the possible start of a range: if a `-` and another character follow it, it expands the range between the two; otherwise it adds the character alone, as a range of one.
A `-` at the end of the set has nothing after it, so it stands for itself.
A `-` at the start is read as `first`, and also stands for itself, unless another `-` and a character follow it.
The loop variable `c` is an `int`, not an `unsigned char`: a range that ends at 255 would otherwise wrap around to 0, and the loop would never end.

### TODO 2 — the table

```C
for (i = 0; i < 256; i++)
	table[i] = i;
for (i = 0; i < n1; i++)
	table[set1[i]] = set2[i < n2 ? i : n2 - 1];
```

The table has one entry for every value a byte can have, and each entry starts as the byte itself.
Each character of SET1 then gets the character at the same position in SET2, or the last character of SET2 when SET2 is shorter.
A character that appears twice in SET1 is written twice, and the second write remains: the last appearance decides, as with `tr`.

```console
echo aa | ./my_tr aa xy
echo abcabc | ./my_tr abc x
echo abcd | ./my_tr abc xyz123
```

```text
yy
xxxxxx
xyzd
```

### TODO 3 — the copy

```C
for (;;) {
	n = read(STDIN_FILENO, buffer, sizeof(buffer));
	if (n == 0)
		break;
	/* ... EINTR, errors ... */
	for (j = 0; j < n; j++)
		buffer[j] = table[buffer[j]];
	if (write_all(STDOUT_FILENO, buffer, n) < 0) {
		perror("write");
		return 1;
	}
}
```

This is the loop of demo 01 on standard input, with one array lookup per byte.
The translation is done in the buffer the bytes were read into, because a byte is always replaced with exactly one byte.
`buffer` is `unsigned char`, so that a byte from `0x80` up is an index from 128 to 255, not a negative index.

### Programs in a pipeline

```console
echo 'Hello, world!' | ./my_tr A-Za-z N-ZA-Mn-za-m
echo 'Hello, world!' | ./my_tr A-Za-z N-ZA-Mn-za-m | ./my_tr A-Za-z N-ZA-Mn-za-m
```

```text
Uryyb, jbeyq!
Hello, world!
```

ROT13 moves every letter 13 places along the alphabet, and 13 more places bring it back, so the translation is its own inverse.
Each `my_tr` reads the output of the one before it without knowing it: a filter works the same on a file, a pipe or a terminal, because it only calls `read()`.

### The cost

On 100 MB of random bytes, with the 64 KiB buffer, `my_tr` makes 1,528 reads and 1,526 writes, and takes 0.17 s.
`tr` takes 0.08 s, and so does `my_tr` built with `-O2`: the difference came from the compiler options, not from the method.
With a buffer of 1 byte, 10 MB take 5.1 s: 20 million system calls for 10 million lookups.

### Errors

| Arguments | `my_tr` | `tr` |
| --- | --- | --- |
| `z-a x` | `range 'z-a' goes backwards` | `range-endpoints of 'z-a' are in reverse collating sequence order` |
| `abc ''` | `SET2 must not be empty` | `when not truncating set1, string2 must be non-empty` |
| `a` | `Usage: ./my_tr SET1 SET2` | `missing operand after 'a'` |

All of them exit with status 1.

### Bytes, not characters

```console
echo 'ăâîșț' | ./my_tr a-z A-Z
```

```text
ăâîșț
```

The output is unchanged.
`ă` is two bytes, `c4 83`, and neither of them is between `a` and `z`.
`my_tr` works on bytes, as GNU `tr` does, and changes a multi-byte character only if a set lists its bytes one by one.

## References

* `man 1 tr`
* `man 7 ascii`
* `man 7 utf-8`
