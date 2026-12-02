#!/usr/bin/env bash
#
# Check the program against tr itself, with two files as in the previous
# task, and then with one: the same name twice, the same file under another
# path, a hard link and a symbolic link.  In place, the file has to keep its
# size and its inode, and hold what tr makes of its old content.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

# Two files.
for size in 0 1 4096 4097 100000; do
	head -c "$size" /dev/urandom > "$dir/input"
	rm -f "$dir/output"
	./tr A z "$dir/input" "$dir/output"
	if cmp -s <(tr A z < "$dir/input") "$dir/output"; then
		echo "ok:   two files, $size bytes"
	else
		echo "FAIL: two files, $size bytes"
		failed=1
	fi
done

# One file, named in four ways.
in_place() {
	local name=$1 output=$2 size=$3 inode

	head -c "$size" /dev/urandom > "$dir/file"
	tr A z < "$dir/file" > "$dir/expected"
	inode=$(stat -c %i "$dir/file")

	if ! ./tr A z "$dir/file" "$output"; then
		echo "FAIL: $name, $size bytes: exit status $?"
		failed=1
	elif ! cmp -s "$dir/expected" "$dir/file"; then
		echo "FAIL: $name, $size bytes: the file is $(stat -c %s "$dir/file") bytes, and not what tr gives"
		failed=1
	elif [[ $(stat -c %i "$dir/file") != "$inode" ]]; then
		echo "FAIL: $name, $size bytes: the file was replaced by another"
		failed=1
	else
		echo "ok:   $name, $size bytes"
	fi
}

: > "$dir/file"
ln "$dir/file" "$dir/hard-link"
ln -s file "$dir/symbolic-link"
mkdir "$dir/sub"

for size in 0 1 4095 4096 4097 100000; do
	in_place "the same name twice" "$dir/file" "$size"
	in_place "another path to the same file" "$dir/sub/../file" "$size"
	in_place "a hard link" "$dir/hard-link" "$size"
	in_place "a symbolic link" "$dir/symbolic-link" "$size"
done

if ./tr a b "$dir/missing" "$dir/output" > /dev/null 2>&1; then
	echo "FAIL: no error for an input file that does not exist"
	failed=1
else
	echo "ok:   an input file that does not exist is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
