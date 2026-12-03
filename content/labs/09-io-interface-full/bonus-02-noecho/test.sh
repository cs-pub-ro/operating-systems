#!/usr/bin/env bash
#
# Check noecho on a terminal, which a test has to make for itself: Python's
# pty module opens a pseudo-terminal and runs a shell on it, and the test
# types into it as a user would.  On that terminal, the passwords must not
# appear in what is shown; the two answers, match and no match, must come out
# with the right exit status; and after the program has ended, normally or
# by Ctrl-C, `stty -a`, run on the same terminal, must report echo on.  Then
# check that a pipe, which is not a terminal, works too.
#
#     ./test.sh

set -u

if ! command -v python3 > /dev/null; then
	echo "FAILED: the test needs python3, to make a terminal"
	exit 1
fi

failed=0

# Run a shell command on a new terminal; after each prompt in the list, type
# the text that follows it.  Print everything the terminal showed.
on_terminal() {
	python3 - "$@" << 'EOF'
import os
import pty
import select
import sys
import time

command, steps = sys.argv[1], sys.argv[2:]
pid, master = pty.fork()
if pid == 0:
    os.execvp("sh", ["sh", "-c", command])

shown = b""


def read_until(want, timeout=5.0):
    global shown
    end = time.time() + timeout
    while time.time() < end:
        if want is not None and want in shown:
            return
        ready, _, _ = select.select([master], [], [], 0.1)
        if ready:
            try:
                data = os.read(master, 1024)
            except OSError:
                return
            if not data:
                return
            shown += data


for i in range(0, len(steps), 2):
    read_until(steps[i].encode())
    time.sleep(0.1)
    os.write(master, steps[i + 1].encode().decode("unicode_escape").encode("latin-1"))
read_until(None, 2.0)
os.waitpid(pid, 0)
sys.stdout.write(shown.decode(errors="replace"))
EOF
}

after='echo "status=$?"; stty -a'

out=$(on_terminal "./noecho; $after" "Password: " 'hunter2\n' "Again: " 'hunter2\n')
if [[ $out != *hunter2* && $out == *"passwords match, 7 character(s)"* && $out == *"status=0"* ]]; then
	echo "ok:   the same password twice: not shown, a match, exit status 0"
else
	echo "FAIL: the same password twice"
	failed=1
fi
if [[ $out =~ [^-]echo[[:space:]] ]]; then
	echo "ok:   echo is on again when the program has ended"
else
	echo "FAIL: echo is still off after the program ended"
	failed=1
fi

out=$(on_terminal "./noecho; $after" "Password: " 'hunter2\n' "Again: " 'Hunter2\n')
if [[ $out != *unter2* && $out == *"do not match"* && $out == *"status=1"* ]]; then
	echo "ok:   two different passwords: not shown, no match, exit status 1"
else
	echo "FAIL: two different passwords"
	failed=1
fi

# The shell traps SIGINT so that it survives the Ctrl-C and goes on to run
# stty; the program itself gets the signal with its default action, and
# catches it.
out=$(on_terminal "trap : INT; ./noecho; $after" "Password: " 'hunt' "hunt" '\x03')
if [[ $out =~ [^-]echo[[:space:]] && $out == *"status=130"* ]]; then
	echo "ok:   Ctrl-C at the prompt: exit status 130, and echo is on again"
else
	echo "FAIL: Ctrl-C at the prompt leaves echo off, or the wrong status"
	failed=1
fi

out=$(printf 'secret\nsecret\n' | ./noecho 2> /dev/null)
status=$?
if [[ $out == *"passwords match, 6 character(s)"* ]] && ((status == 0)); then
	echo "ok:   from a pipe, which is not a terminal"
else
	echo "FAIL: from a pipe: '$out', exit status $status"
	failed=1
fi

if printf 'only one line\n' | ./noecho > /dev/null 2>&1; then
	echo "FAIL: the input ended before the second password, and the exit status is 0"
	failed=1
else
	echo "ok:   the input ends before the second password: an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
