# Demo 02: A Hex Dump of a Part of a File

**Tools:** GCC, Make, xxd, strace

**Directory**: `demo-02-xxd-range/`

## Goal

Reference version of the hex dump with an offset and a length: go to a place in a file without reading what is before it, and stop after a given number of bytes.
It introduces the file pointer as something a program can set.

## Background

Every open file has a file pointer: the offset at which the next read or write takes place.
Reading moves it forward by what was read, which is why a loop of `fread()` calls goes through a file without ever saying where it is.

`fseek()` sets it:

```C
int fseek(FILE *stream, long offset, int whence);
long ftell(FILE *stream);
```

| `whence` | `offset` is counted from | Typical use |
| --- | --- | --- |
| `SEEK_SET` | the start of the file | go to byte 4096 |
| `SEEK_CUR` | where the pointer is | skip 16 bytes, or go back 16 |
| `SEEK_END` | the end of the file | `-32`: the last 32 bytes; `0`: the end itself |

`ftell()` returns the position, always counted from the start.

The program takes `<file> <offset> [length]`, like `xxd -s <offset> -l <length> <file>`.
A negative offset is counted from the end, as `xxd -s -32` does; without a length the dump runs to the end of the file.

Files:

* `xxd_range.c` - the program.
* `hexline.c`, `hexline.h` - `format_line()`, as in the first demo.
* `test.sh` - the program against `xxd -s -l`, for thirteen offsets and eight lengths.

## Build & Run

```console
make
./xxd_range xxd_range.c 0 40
./xxd_range xxd_range.c -20
```

```text
00000000: 2f2f 2053 5044 582d 4c69 6365 6e73 652d  // SPDX-License-
00000010: 4964 656e 7469 6669 6572 3a20 4253 442d  Identifier: BSD-
00000020: 332d 436c 6175 7365                      3-Clause
0000073a: 6661 696c 3a0a 0972 6574 7572 6e20 2d31  fail:..return -1
0000074a: 3b0a 7d0a                                ;.}.
```

The second command shows the last 20 bytes of the file, and the offsets in front of the lines are where those bytes are, counted from the start.

## Results and Explanations

### TODO 1 — the move

```C
if (fseek(in, offset, offset < 0 ? SEEK_END : SEEK_SET) < 0) {
	perror("fseek");
	goto fail_in;
}
```

One call, and nothing is read by it.
A negative offset is passed as it is with `SEEK_END`: -20 from the end is 20 bytes before the end.

The call fails for a position before the start of the file (*Invalid argument*), and for anything that has no positions at all:

```console
echo hi | ./xxd_range /dev/stdin 1
```

```text
fseek: Illegal seek
```

A pipe is a stream that passes once.
There is no byte 1 to go to, only the next byte.

Going past the end of a file is not an error.
The pointer is put there, the next `fread()` finds nothing, and the program prints nothing, as `xxd` does.

### TODO 2 — where that is

```C
pos = ftell(in);
```

After `fseek(in, 4096, SEEK_SET)` the program knows the position.
After `fseek(in, -20, SEEK_END)` it does not, unless it knows the size of the file, and `ftell()` is how it finds out.
The same pair, `fseek(in, 0, SEEK_END)` and `ftell(in)`, is the way to ask a `FILE` for the size of its file, and `02-tac` uses it.

### TODO 3 — the limit

```C
while (length > 0) {
	want = length < BYTES_PER_LINE ? length : BYTES_PER_LINE;
	n = fread(data, 1, want, in);
	if (n == 0)
		break;

	len = format_line(line, pos, data, n);
	if (fwrite(line, 1, len, stdout) != len) {
		perror("fwrite");
		goto fail_in;
	}
	pos += n;
	length -= n;
}
```

The loop now has two ways to end: the length runs out, or the file does.
The last line of the part is short when the length is not a multiple of sixteen, and it is short in the middle of the file, so `fread()` has to be asked for fewer bytes; reading sixteen and printing some of them would work too, and would leave the file pointer in the wrong place for anyone who went on reading.

### What the kernel is asked

A 16 MiB file, an offset of a million, 32 bytes:

```console
strace -e trace=lseek,read ./xxd_range big.bin 1000000 32
```

```text
lseek(3, 999424, SEEK_SET)              = 999424
read(3, "\25\1m\4\204~\17M\231d\35\304\246\vx\34Z\346\306rW\4\262\232\227\2661r\3\2 \347"..., 576) = 576
read(3, "\"\233\263T\313\230\2672H\25\33\344N\371v\17\301\312\310\n\v^\22\302:v\226\236\2079\200\17"..., 4096) = 4096
000f4240: 229b b354 cb98 b732 4815 1be4 4ef9 760f  "..T...2H...N.v.
000f4250: c1ca c80a 0b5e 12c2 3a76 969e 8739 800f  .....^..:v...9..
```

(`strace` also shows one `read` of 832 bytes before these: the loader, reading the C library.)

`fseek()` became `lseek()`, the system call that sets the file pointer of a descriptor.
Nothing before the offset was read, whether it is a million bytes in or a billion: that is the point of the call.

The numbers are not the ones the program gave, though.
The program asked for position 1,000,000 and for 16 bytes, twice.
The C library went to 999,424, which is 244 times 4,096, read and dropped the 576 bytes up to the million, and then read 4,096 bytes, of which the program used 32.
It keeps its buffer lined up with the blocks of the file, and it reads ahead, on the guess that a program that read sixteen bytes will want the next sixteen.
Here the guess was wrong and cost one read of 4 KiB; in the first demo it was right a million times.

## References

* `man 3 fseek`, `man 3 ftell`
* `man 2 lseek`
* `man 1 xxd`: `-s` and `-l`
* Lecture 09, part 06: what each call does to the file pointer and to the size.
