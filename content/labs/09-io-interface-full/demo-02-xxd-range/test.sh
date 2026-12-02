#!/usr/bin/env bash
#
# Check the program against `xxd -s <offset> -l <length>`: the same part of
# the file, with the same offsets in front of the lines.  The offsets are
# counted from the start and from the end, and the parts start and end in
# the middle of a line, at the end of the file and beyond it.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

head -c 10000 /dev/urandom > "$dir/input"

for offset in 0 1 16 100 4096 9990 9999 10000 20000 -1 -16 -100 -10000; do
	for length in 0 1 16 17 100 5000 20000; do
		if ! cmp -s <(xxd -s "$offset" -l "$length" "$dir/input") \
			<(./xxd_range "$dir/input" "$offset" "$length"); then
			echo "FAIL: offset $offset, length $length"
			failed=1
		fi
	done
	if ! cmp -s <(xxd -s "$offset" "$dir/input") \
		<(./xxd_range "$dir/input" "$offset"); then
		echo "FAIL: offset $offset, no length"
		failed=1
	fi
	echo "ok:   offset $offset, lengths 0, 1, 16, 17, 100, 5000, 20000 and none"
done

# Further back than the start of the file: there is no such position.
if ./xxd_range "$dir/input" -10001 16 > /dev/null 2>&1; then
	echo "FAIL: no error for an offset before the start of the file"
	failed=1
else
	echo "ok:   an offset before the start of the file is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
