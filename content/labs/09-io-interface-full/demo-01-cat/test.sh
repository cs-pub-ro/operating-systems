#!/usr/bin/env bash
#
# Check the three cats against the real one: on an empty file, a text file,
# a binary file whose size is a multiple of no buffer size, several files at
# once, and a file larger than every buffer.  Then check that a missing file
# is reported, makes the exit status non-zero, and does not stop the files
# after it from being printed; that the mmap variant refuses what cannot be
# mapped; and that the output can go to a pipe as well as to a file.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

: > "$dir/empty"
printf 'one line\nand a second one, without a newline at the end' > "$dir/text"
head -c $((1024 * 1024 + 13)) /dev/urandom > "$dir/binary"
seq 1 2000000 > "$dir/big"

check() {
	local name=$1
	shift

	if cmp -s <(cat "$@") <("./$name" "$@"); then
		return 0
	fi
	echo "FAIL: $name $*: the output differs from cat's"
	failed=1
	return 1
}

for name in cat_stdio cat_syscall cat_mmap; do
	ok=1
	check "$name" "$dir/empty" || ok=0
	check "$name" "$dir/text" || ok=0
	check "$name" "$dir/binary" || ok=0
	check "$name" "$dir/big" || ok=0
	check "$name" "$dir/text" "$dir/empty" "$dir/binary" "$dir/text" || ok=0
	((ok)) && echo "ok:   $name: same bytes as cat on 5 inputs"

	if "./$name" "$dir/big" | cmp -s - "$dir/big"; then
		echo "ok:   $name: same bytes through a pipe"
	else
		echo "FAIL: $name: different bytes through a pipe"
		failed=1
	fi

	out=$("./$name" "$dir/no-such-file" "$dir/text" 2> "$dir/err")
	status=$?
	if ((status != 0)) && [[ $out == "$(cat "$dir/text")" ]] && grep -q 'no-such-file' "$dir/err"; then
		echo "ok:   $name: a missing file is reported, exit status $status, the next file still printed"
	else
		echo "FAIL: $name: a missing file: exit status $status, stderr: $(cat "$dir/err")"
		failed=1
	fi
done

if echo hello | ./cat_mmap /dev/stdin > /dev/null 2> "$dir/err"; then
	echo "FAIL: cat_mmap accepted a pipe"
	failed=1
else
	echo "ok:   cat_mmap refuses a pipe: $(cat "$dir/err")"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
