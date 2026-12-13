#!/usr/bin/env bash
#
# Check the program against tee: the same bytes on the standard output and in
# the file, for inputs of several sizes, text and binary.  Then a file that
# existed, a file that cannot be created, and a reader that leaves early.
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

for size in 0 1 4095 4096 4097 100000 3000001; do
	head -c "$size" /dev/urandom > "$dir/input"
	rm -f "$dir/file"
	./tee "$dir/file" < "$dir/input" > "$dir/output"
	status=$?
	if [[ $status -ne 0 ]]; then
		fail "$size bytes: exit status $status"
	elif ! cmp -s "$dir/input" "$dir/output"; then
		fail "$size bytes: the standard output differs from the input"
	elif ! cmp -s "$dir/input" "$dir/file"; then
		fail "$size bytes: the file differs from the input"
	else
		ok "$size bytes"
	fi
done

# Through pipes on both sides, as it is used.
if seq 1 200000 | ./tee "$dir/file" | cmp -s - <(seq 1 200000) &&
	cmp -s "$dir/file" <(seq 1 200000); then
	ok "between two pipes"
else
	fail "between two pipes"
fi

head -c 5000 /dev/zero > "$dir/file"
echo short | ./tee "$dir/file" > /dev/null
if [[ $(cat "$dir/file") == short ]]; then
	ok "a file that existed and was longer is emptied first"
else
	fail "a file that existed and was longer was not emptied"
fi

if echo text | ./tee "$dir/no-such-directory/file" > /dev/null 2>&1; then
	fail "no error for a file that cannot be created"
else
	ok "a file that cannot be created is an error"
fi

# The reader takes one line and leaves; the program must end as well.
# shellcheck disable=SC2016
if timeout 10 bash -c 'yes | ./tee "$1" | head -1 > /dev/null' _ "$dir/file"; then
	ok "a reader that leaves early does not leave the program running"
else
	fail "the program was still running after its reader left"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
