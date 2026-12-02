# Session 09: The I/O Interface. File I/O

So far the programs of these sessions were given their input and output ready-made: a helper read the file, a helper printed the result.
This session is where you write those parts yourself.

* Reading and writing a file with the functions of the C library: `fopen()`, `fread()`, `fwrite()`, `fseek()`, `fclose()`.
* Doing the same with the system calls under them: `open()`, `read()`, `write()`, `lseek()`, `close()`.
* Doing it with no call at all in the loop, on a file mapped in memory with `mmap()`.
* The file pointer: where it is, what moves it, and who shares it.
* A file as the place where data outlives the program that wrote it.

## Learning objectives

By the end of this session you should be able to:

* Open a file for reading, for writing or for both, with `fopen()` and with `open()`, and say what each mode and each flag does to a file that exists and to one that does not.
* Write the loop that reads a file to its end, with `fread()` and with `read()`, and tell the end of the file from an error.
* Check every call that can fail, and release what is open on every way out of the program.
* Say what the buffer of the C library is, count the system calls a program makes with `strace`, and explain the count.
* Move the file pointer with `fseek()` and `lseek()`, from the start, from the end and from where it is, and use it to find the size of a file and to read a file backwards.
* Map a file with `mmap()`, read and write it as memory, and say what a mapping cannot do that `write()` can.
* Store fixed-size records in a file, and read one back knowing only its number.
* Explain why threads that use one open file have to take turns, even when they only read.

## Prerequisites and required tools

* Lecture 09, for the vocabulary: I/O channel, file descriptor, file descriptor table, file pointer.
* Session 03: buffers, `malloc()`, `mmap()` for anonymous memory, and the labels at the end of `main()` that release things in order.
* Session 07, for the last exercise: the in-memory database with a mutex in it.
* A Linux environment with `gcc`, `make`, `strace`, `xxd`, `cmp`, `diff`, `od`, `stat`, `tac`, `tail` and `tr` installed.

Check that your system has all it needs for the lab, by downloading and running the [`check-prerequisites.sh` script](https://github.com/cs-pub-ro/operating-systems/blob/main/scripts/check-prerequisites.sh):

```console
wget http://raw.githubusercontent.com/cs-pub-ro/operating-systems/refs/heads/main/scripts/check-prerequisites.sh
chmod a+x check-prerequisites.sh
./check-prerequisites.sh
```

The script installs nothing.
It reports what is missing and prints the command that installs it on your distribution.

If something is missing, be sure to install and configure it.

## Getting the lab archive

Download [`09-io-interface.zip`](https://github.com/cs-pub-ro/operating-systems/raw/lab-archives/09-io-interface.zip), then unzip it and change into the directory it creates:

```console
wget https://github.com/cs-pub-ro/operating-systems/raw/lab-archives/09-io-interface.zip
unzip 09-io-interface.zip
cd 09-io-interface/
```

Work inside that directory for the rest of the session.

## Task order

The two demos come first, solved together with the teaching assistant.
The core exercises are then solved individually or in teams, in the numeric order shown.
The bonus exercises are optional: start them if you finish the core exercises, or take them home.

| Order | Task | Type | Objective |
| --- | --- | --- | --- |
| 1 | [`demo-01-xxd`](demo-01-xxd) | Demo | One hex dump, written three times: with the C library, with system calls, and with the files mapped in memory. |
| 2 | [`demo-02-xxd-range`](demo-02-xxd-range) | Demo | A hex dump of a part of a file: `fseek()` to get there without reading what is before. |
| 3 | [`01-copy-file`](01-copy-file) | Core | Copy a file with `fopen()`, `fread()`, `fwrite()` and `fclose()`. |
| 4 | [`02-tac`](02-tac) | Core | Print the lines of a file last to first: its size, all of it in memory, and a walk backwards. |
| 5 | [`03-tail`](03-tail) | Core | Print the last lines of a file by reading it from the end, with `lseek()` and `read()`. |
| 6 | [`04-persistent-db`](04-persistent-db) | Core | The database of session 07, with its records in a file instead of in an array. |
| 7 | [`bonus-01-tr`](bonus-01-tr) | Bonus | Replace a character with another, from one file to another, with system calls. |
| 8 | [`bonus-02-tr-in-place`](bonus-02-tr-in-place) | Bonus | The same when the two files are one: change a file where it lies. |
| 9 | [`bonus-03-ls`](bonus-03-ls) | Bonus | List a directory: the entries, and what the kernel knows about each. |
| 10 | [`bonus-04-password`](bonus-04-password) | Bonus | Read a password without showing it: the terminal is a device, and it has settings. |

Unlike the programs of session 07, most of these do nothing until you have written them.
The skeletons check their arguments and say what is to be done; the variables, the calls and the checks are yours.

Three habits are worth forming in this session.

* **Check every call.**
  Opening a file fails for a dozen ordinary reasons, and a program that goes on regardless fails later, somewhere else, with a message that explains nothing.
  `perror()` turns the reason into a sentence.
* **Compare with the real tool.**
  `xxd`, `tac`, `tail` and `tr` are installed, and each of your programs has to produce what they produce, byte for byte.
  `cmp` and `diff` compare better than your eyes do.
* **Look at what the program asks of the kernel.**
  `strace -c ./program ...` counts its system calls, and `strace -e trace=read,write,lseek ./program ...` shows them.
  Two programs with the same output can differ a thousand times over in that count.

Each exercise directory has a `README.md` with the task itself.
Where there is also a `FURTHER.md`, it holds optional extensions and questions to dig into once the task is done.
