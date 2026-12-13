#!/usr/bin/env bash
#
# Check the file against the one that the shell makes with `&>`, then the
# exit status, which has to be the one of the command, and what the program
# itself prints, which is nothing.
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

./noisy 20 &> "$dir/expected"
out=$(./redirect "$dir/file" ./noisy 20 2>&1)
status=$?
if [[ $status -ne 0 ]]; then
	fail "noisy: exit status $status"
elif [[ -n $out ]]; then
	fail "noisy: something was printed outside the file: $out"
elif ! cmp -s "$dir/expected" "$dir/file"; then
	fail "noisy: the file is not the one that &> makes"
else
	ok "noisy: both outputs in the file, as with &>"
fi

./redirect "$dir/file" ./noisy 2
if [[ $(wc -l < "$dir/file") -eq 2 ]]; then
	ok "a file that existed is emptied first"
else
	fail "a file that existed was not emptied"
fi

./redirect "$dir/file" sh -c 'echo out; echo err >&2; exit 7'
status=$?
if [[ $status -eq 7 ]] && grep -q out "$dir/file" && grep -q err "$dir/file"; then
	ok "the exit status of the command (7) is the exit status of the program"
else
	fail "a command that exits with 7: exit status $status"
fi

./redirect "$dir/file" no-such-command 2> /dev/null
status=$?
if [[ $status -eq 127 ]]; then
	ok "a command that does not exist: exit status 127"
else
	fail "a command that does not exist: exit status $status"
fi
if [[ -s "$dir/file" ]]; then
	ok "the message for it is in the file"
else
	fail "the message for a command that does not exist is not in the file"
fi

./redirect "$dir/file" sh -c 'kill -TERM $$'
status=$?
if [[ $status -eq 143 ]]; then
	ok "a command that a signal ends: exit status 128 + 15"
else
	fail "a command that a signal ends: exit status $status"
fi

if ./redirect "$dir/no-such-directory/file" ./noisy > /dev/null 2>&1; then
	fail "no error for a file that cannot be created"
else
	ok "a file that cannot be created is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
