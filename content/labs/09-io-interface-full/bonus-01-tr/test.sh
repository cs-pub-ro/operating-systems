#!/usr/bin/env bash
#
# Check the program against tr itself: the output file has to be what
# `tr <from> <to> < input` prints.  The inputs are text and bytes of every
# value, of the sizes around the block the program reads.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

check() {
	local name=$1 from=$2 to=$3

	rm -f "$dir/output"
	if ! ./tr "$from" "$to" "$dir/input" "$dir/output"; then
		echo "FAIL: $name: exit status $?"
		failed=1
	elif ! cmp -s <(tr "$from" "$to" < "$dir/input") "$dir/output"; then
		echo "FAIL: $name: the output is not the one of tr"
		failed=1
	else
		echo "ok:   $name"
	fi
}

: > "$dir/input"
check "an empty file" a b

printf 'banana bandana\n' > "$dir/input"
check "a short text, a to o" a o
check "a short text, a character that is not in it" x y
check "a short text, a space to an underscore" ' ' _

for size in 4095 4096 4097 1000000; do
	head -c "$size" /dev/urandom > "$dir/input"
	check "$size random bytes, A to z" A z
done

# An output that exists and is longer than the input.
printf 'aaa\n' > "$dir/input"
head -c 5000 /dev/zero > "$dir/output"
./tr a b "$dir/input" "$dir/output"
if [[ $(cat "$dir/output") == bbb ]]; then
	echo "ok:   an output file that existed and was longer"
else
	echo "FAIL: an output file that existed and was longer was not emptied"
	failed=1
fi

if ./tr a b "$dir/missing" "$dir/output" > /dev/null 2>&1; then
	echo "FAIL: no error for an input file that does not exist"
	failed=1
else
	echo "ok:   an input file that does not exist is an error"
fi

if ./tr ab c "$dir/input" "$dir/output" > /dev/null 2>&1; then
	echo "FAIL: no error for a <from> of two characters"
	failed=1
else
	echo "ok:   a <from> of two characters is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
