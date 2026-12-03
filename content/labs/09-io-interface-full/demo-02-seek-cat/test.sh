#!/usr/bin/env bash
#
# Check seek_cat against `tail -c +N`, which prints a file from byte N on,
# counting from 1: seek_cat's offset N is tail's N + 1.  The offsets are the
# start, the middle, the last byte, the end, and well past the end, on a text
# file and on a binary one.  Then check that what is not an offset is
# refused, and that something that cannot be seeked is reported as an error.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

printf 'Hello, world!\n' > "$dir/hello"
head -c 100000 /dev/urandom > "$dir/binary"

for file in "$dir/hello" "$dir/binary"; do
	size=$(stat -c %s "$file")
	ok=1
	for offset in 0 1 7 $((size / 2)) $((size - 1)) "$size" $((size + 1)) 1000000000; do
		if ! cmp -s <(./seek_cat "$file" "$offset" 2> /dev/null) <(tail -c +$((offset + 1)) "$file"); then
			echo "FAIL: $(basename "$file") from offset $offset: not the bytes tail -c prints"
			failed=1
			ok=0
		fi
		if ! ./seek_cat "$file" "$offset" > /dev/null 2>&1; then
			echo "FAIL: $(basename "$file") from offset $offset: non-zero exit status"
			failed=1
			ok=0
		fi
	done
	((ok)) && echo "ok:   $(basename "$file"), $size bytes: 8 offsets, from 0 to past the end"
done

report=$(./seek_cat "$dir/hello" 7 2>&1 > /dev/null)
if [[ $report == *"from 7 to 14"* ]]; then
	echo "ok:   the offset is reported: $report"
else
	echo "FAIL: the offset report: $report"
	failed=1
fi

for offset in -1 +5 " 5" abc 12abc "" 99999999999999999999; do
	if ./seek_cat "$dir/hello" "$offset" > /dev/null 2>&1; then
		echo "FAIL: '$offset' was taken for an offset"
		failed=1
	fi
done
echo "ok:   7 arguments that are not offsets, refused"

if echo hello | ./seek_cat /dev/stdin 2 > /dev/null 2>&1; then
	echo "FAIL: a pipe was seeked"
	failed=1
else
	echo "ok:   a pipe cannot be seeked, and that is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
