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

The translation uses a table of 256 entries, one for each value a byte can have, that says what the byte is replaced with.
The table is built once; after that, translating the input costs one array lookup per byte.

`my_tr.c` contains `next_char()`, which reads one character of a set and converts an escape into the character it stands for, the checks of the arguments, and the buffers.
`tr` takes no file names: it always reads standard input, and the shell's redirections and pipes connect it to a file or to another program.

## Your Task

Open `my_tr.c` and complete the three TODOs.

1. **`expand_set()`** — convert a set as written on the command line into the list of characters it stands for, with the ranges expanded.
1. **The table** — what each byte is replaced with.
1. **The copy** — standard input to standard output, through the table.

## Build & Run

```console
make
echo 'Hello, world!' | ./my_tr a-z A-Z
./my_tr ' ' '\n' < README.md | head
```

## Check Your Work

* Compare the output with `tr` on the same input and the same sets, using `cmp` rather than reading the outputs: `a-z A-Z`, `abc x`, `abc xyz123`, `aa xy`, `' ' '\n'`, `a- xy`.
  Run both with `LC_ALL=C`, so that `tr` works on bytes, as `my_tr` does.
* Before running `tr A-Za-z N-ZA-Mn-za-m`, predict what it does to a text, and what running it twice does.
* Give it a binary file and a large file, and check that only the bytes of SET1 changed; `./my_tr x x < file | cmp - file` is one way to do it.
* Connect two of them in a pipeline, the second undoing the first, and compare the result with the input.
* Try a backward range, `z-a`, and an empty second set, and compare the error messages with those of `tr`.
