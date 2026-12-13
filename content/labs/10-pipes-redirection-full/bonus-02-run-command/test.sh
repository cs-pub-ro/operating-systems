#!/usr/bin/env bash
#
# Check run_command() through the two programs that use it: reading from a
# command, with file names that a shell would take apart, and writing to one.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

ok() {
	echo "ok:   $1"
}

fail() {
	echo "FAIL: $1"
	failed=1
}

run=$PWD/lines_run
shout=$PWD/shout
cd "$dir" || exit 1

seq 1 42 > plain.txt
seq 1 7 > "my notes.txt"
seq 1 3 > "x; echo hacked"
seq 1 5 > "-n"
: > empty

check() {
	local name=$1 lines=$2 out

	out=$(timeout 10 "$run" "$name" 2>&1)
	if [[ $out == "$lines lines"* ]]; then
		ok "$lines lines in '$name'"
	else
		fail "'$name': the program said: $out"
	fi
}

check plain.txt 42
check "my notes.txt" 7
check "x; echo hacked" 3
check "-n" 5
check empty 0

if timeout 10 "$run" no-such-file > /dev/null 2>&1; then
	fail "no error for a file that does not exist"
else
	ok "a command that fails is an error"
fi

out=$(timeout 10 "$shout" hello pipes)
status=$?
if [[ $out == "HELLO PIPES" && $status -eq 0 ]]; then
	ok "writing to a command: $out"
else
	fail "writing to a command: got '$out', exit status $status"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
