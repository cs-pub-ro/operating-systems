#!/usr/bin/env bash
#
# Check the copy against the original, byte for byte, for files of the sizes
# that go wrong: nothing, one byte, the size of the buffer with a byte less
# and a byte more, and a few megabytes of bytes of every value.  Then the
# three ways the program is expected to fail.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

for size in 0 1 4095 4096 4097 8192 3000001; do
	head -c "$size" /dev/urandom > "$dir/source"
	rm -f "$dir/copy"
	out=$(./copy "$dir/source" "$dir/copy")
	status=$?
	if [[ $status -ne 0 ]]; then
		echo "FAIL: $size bytes: exit status $status"
		failed=1
	elif ! cmp -s "$dir/source" "$dir/copy"; then
		echo "FAIL: $size bytes: the copy differs from the source"
		failed=1
	elif [[ $out != "copied $size bytes" ]]; then
		echo "FAIL: $size bytes: the program said: $out"
		failed=1
	else
		echo "ok:   $size bytes"
	fi
done

# A destination that exists and is longer than the source.
head -c 100 /dev/urandom > "$dir/source"
head -c 5000 /dev/zero > "$dir/copy"
./copy "$dir/source" "$dir/copy" > /dev/null
if cmp -s "$dir/source" "$dir/copy"; then
	echo "ok:   a destination that existed and was longer"
else
	echo "FAIL: a destination that existed and was longer was not emptied"
	failed=1
fi

if ./copy "$dir/missing" "$dir/copy" > /dev/null 2>&1; then
	echo "FAIL: no error for a source that does not exist"
	failed=1
else
	echo "ok:   a source that does not exist is an error"
fi

if ./copy "$dir/source" "$dir/no-such-directory/copy" > /dev/null 2>&1; then
	echo "FAIL: no error for a destination that cannot be created"
	failed=1
else
	echo "ok:   a destination that cannot be created is an error"
fi

# /dev/full takes no data: every write to it fails with "no space left".
if [[ -c /dev/full ]]; then
	if ./copy "$dir/source" /dev/full > /dev/null 2>&1; then
		echo "FAIL: no error when the destination is full"
		failed=1
	else
		echo "ok:   a destination that is full is an error"
	fi
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
