#!/usr/bin/env bash
#
# Check the program against tail itself: `./tail <n> <file>` has to print
# what `tail -n <n> <file>` prints.  The files are the ones that go wrong:
# no lines, a last line with no newline, more lines asked for than there
# are, lines longer than the block the program reads, and a line that ends
# exactly where a block does.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

check() {
	local name=$1 lines

	for lines in 0 1 2 3 10 1000 10000000; do
		if ! cmp -s <(tail -n "$lines" "$dir/input") \
			<(./tail "$lines" "$dir/input"); then
			echo "FAIL: $name, last $lines lines"
			failed=1
			return
		fi
	done
	echo "ok:   $name"
}

: > "$dir/input"
check "an empty file"

printf 'one line\n' > "$dir/input"
check "one line"

printf 'first\nsecond\nthird' > "$dir/input"
check "three lines, the last with no newline"

printf '\n\n\n\n\n' > "$dir/input"
check "five empty lines"

seq 1 100000 > "$dir/input"
check "100,000 lines"

# Lines of 10,000 characters: several blocks hold no newline at all.
awk 'BEGIN { for (i = 0; i < 20; i++) { for (j = 0; j < 1000; j++) printf "0123456789"; print "" } }' > "$dir/input"
check "lines longer than a block"

# Lines of 64 bytes, newline included: one of them ends where a block ends.
awk 'BEGIN { for (i = 0; i < 128; i++) print "012345678901234567890123456789012345678901234567890123456789012" }' > "$dir/input"
check "a line that ends where a block ends"

if ./tail 3 "$dir/missing" > /dev/null 2>&1; then
	echo "FAIL: no error for a file that does not exist"
	failed=1
else
	echo "ok:   a file that does not exist is an error"
fi

# The last 3 lines of a large file take a few reads, not thousands.
seq 1 5000000 > "$dir/input"
if command -v strace > /dev/null; then
	strace -e trace=read -o "$dir/trace" ./tail 3 "$dir/input" > /dev/null
	reads=$(grep -c '^read(' "$dir/trace")
	if ((reads > 10)); then
		echo "FAIL: $reads read() calls for the last 3 lines of a 39 MB file"
		failed=1
	else
		echo "ok:   $reads read() calls in all for the last 3 lines of a 39 MB file"
	fi
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
