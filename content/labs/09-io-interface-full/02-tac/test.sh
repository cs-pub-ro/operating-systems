#!/usr/bin/env bash
#
# Check the program against tac itself, on the files that go wrong: no lines
# at all, one line, a last line with no newline at its end, empty lines, and
# a file a few megabytes long.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

check() {
	local name=$1

	if cmp -s <(tac "$dir/input") <(./tac "$dir/input"); then
		echo "ok:   $name"
	else
		echo "FAIL: $name"
		failed=1
	fi
}

: > "$dir/input"
check "an empty file"

printf 'one line\n' > "$dir/input"
check "one line"

printf 'no newline' > "$dir/input"
check "one line with no newline"

printf '\n' > "$dir/input"
check "one empty line"

printf 'first\nsecond\nthird\n' > "$dir/input"
check "three lines"

printf 'first\nsecond\nthird' > "$dir/input"
check "three lines, the last with no newline"

printf '\n\nfirst\n\n\nsecond\n\n' > "$dir/input"
check "empty lines at the start, in the middle and at the end"

seq 1 500000 > "$dir/input"
check "500,000 lines"

if ./tac "$dir/missing" > /dev/null 2>&1; then
	echo "FAIL: no error for a file that does not exist"
	failed=1
else
	echo "ok:   a file that does not exist is an error"
fi

# A pipe has no size and cannot be read twice: the program has to say so.
if seq 1 10 | ./tac /dev/stdin > /dev/null 2>&1; then
	echo "FAIL: no error for an input that cannot be seeked"
	failed=1
else
	echo "ok:   a pipe is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
