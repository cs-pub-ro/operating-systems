#!/usr/bin/env bash
#
# Check the three things the program does: a SIGHUP does not end the command,
# an output that is not a terminal is left alone, and an output that is a
# terminal goes to nohup.out, appended.  The terminal is made with script(1).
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

program=$PWD/nohup
cd "$dir" || exit 1

"$program" sleep 5 > /dev/null 2>&1 &
pid=$!
sleep 0.3
kill -HUP "$pid"
sleep 0.3
if kill -0 "$pid" 2> /dev/null; then
	ok "the command is still running after a SIGHUP"
	kill "$pid"
else
	fail "a SIGHUP ended the command"
fi
wait "$pid" 2> /dev/null

out=$("$program" echo hello 2> /dev/null)
if [[ $out == hello && ! -e nohup.out ]]; then
	ok "an output that is not a terminal is left alone"
else
	fail "an output that is not a terminal: got '$out', nohup.out: $(ls nohup.out 2>&1)"
fi

"$program" sh -c 'exit 7' > /dev/null 2>&1
status=$?
if [[ $status -eq 7 ]]; then
	ok "the exit status is the one of the command"
else
	fail "a command that exits with 7: exit status $status"
fi

"$program" no-such-command > /dev/null 2>&1
status=$?
if [[ $status -eq 127 ]]; then
	ok "a command that does not exist: exit status 127"
else
	fail "a command that does not exist: exit status $status"
fi

if command -v script > /dev/null && script -qec true /dev/null > /dev/null 2>&1; then
	rm -f nohup.out
	script -qec "'$program' echo first" /dev/null > screen.txt 2>&1
	script -qec "'$program' sh -c 'echo second; echo third >&2'" /dev/null >> screen.txt 2>&1
	if [[ $(tr -d '\r' < nohup.out 2> /dev/null) == $'first\nsecond\nthird' ]]; then
		ok "on a terminal: both outputs in nohup.out, appended"
	else
		fail "on a terminal: nohup.out holds: $(cat nohup.out 2>&1)"
	fi
	if grep -q -e first -e second -e third screen.txt; then
		fail "on a terminal: the output of the command reached the terminal"
	else
		ok "on a terminal: nothing of the command on the terminal"
	fi
else
	echo "skip: script(1) cannot make a terminal here; the terminal checks were not run"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
