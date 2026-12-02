#!/usr/bin/env bash
#
# Check the program twice.  First with the passwords coming down a pipe,
# where there is no terminal and nothing to turn off: the program has to
# read them all the same.  Then on a terminal of its own, made by script(1),
# with the passwords typed into it: what is typed must not come back in the
# output, and the terminal must echo again when the program is done.
#
#     ./test.sh

set -u

failed=0

check() {
	local name=$1 input=$2 pattern=$3 status=$4 out

	out=$(printf '%b' "$input" | ./password 2>&1)
	if [[ $? -ne $status ]] || ! grep -q "$pattern" <<< "$out"; then
		echo "FAIL: $name: $out"
		failed=1
	else
		echo "ok:   $name"
	fi
}

check "a pipe, the same password twice" 'hunter2\nhunter2\n' 'match: 7 characters' 0
check "a pipe, two different passwords" 'hunter2\nhunter3\n' 'do not match' 1
check "a pipe, a password with spaces" 'correct horse\ncorrect horse\n' 'match: 13 characters' 0
check "a pipe, nothing at all" '' 'no password' 255

if ! command -v script > /dev/null; then
	echo "note: script(1) is not installed; the terminal part was not checked"
elif ! script -qec true /dev/null > /dev/null 2>&1; then
	echo "note: script(1) cannot make a terminal here; the terminal part was not checked"
else
	# The sleeps give the program time to turn the echo off before the
	# password arrives, as a person typing would.
	out=$( (sleep 0.5; printf 'hunter2\n'; sleep 0.5; printf 'hunter2\n'; sleep 0.5) |
		script -qec './password; stty -a' /dev/null 2>&1)

	if grep -q 'hunter2' <<< "$out"; then
		echo "FAIL: a terminal: the password was echoed"
		failed=1
	else
		echo "ok:   a terminal: the password is not shown"
	fi

	if grep -q 'match: 7 characters' <<< "$out"; then
		echo "ok:   a terminal: the two passwords were read"
	else
		echo "FAIL: a terminal: the passwords were not read: $out"
		failed=1
	fi

	if grep -qE '(^|[ ;])echo([ ;]|$)' <<< "$out"; then
		echo "ok:   a terminal: the echo is back on afterwards"
	else
		echo "FAIL: a terminal: the echo was left off"
		failed=1
	fi
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
