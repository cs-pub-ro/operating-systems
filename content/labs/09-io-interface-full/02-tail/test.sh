#!/usr/bin/env bash
#
# Check my_tail against tail, on the inputs where a backward scan goes
# wrong: an empty file, a file of newlines only, a last line with no newline,
# fewer lines than asked for, a line longer than a block, and newlines that
# fall exactly on the edges of the 4096-byte blocks.  Every input is given
# three ways: as a file name, as standard input redirected from the file,
# which can be seeked, and through a pipe, which cannot.  Last, a large file:
# the last lines of it must cost a handful of reads, not one per block.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

: > "$dir/empty"
printf '\n\n\n' > "$dir/newlines"
printf 'one\ntwo\nthree' > "$dir/no-final-newline"
printf 'only line\n' > "$dir/one-line"
seq 1 5 > "$dir/five"
{
	head -c 10000 /dev/zero | tr '\0' x
	echo
	echo short
	head -c 9000 /dev/zero | tr '\0' y
} > "$dir/long-lines"
# Newlines at offsets 4095, 4096, 8191 and 8192: the edges of the blocks.
{
	head -c 4095 /dev/zero | tr '\0' a
	echo
	echo
	head -c 4093 /dev/zero | tr '\0' b
	echo
	echo
	echo last
} > "$dir/block-edges"
seq 1 100000 > "$dir/numbers"

check() {
	local file=$1 n=$2

	if ! cmp -s <(./my_tail -n "$n" "$file") <(tail -n "$n" "$file"); then
		echo "FAIL: -n $n $(basename "$file"), as a file name"
		return 1
	fi
	if ! cmp -s <(./my_tail -n "$n" < "$file") <(tail -n "$n" "$file"); then
		echo "FAIL: -n $n $(basename "$file"), on standard input from the file"
		return 1
	fi
	if ! cmp -s <(./my_tail -n "$n" < <(cat "$file")) <(tail -n "$n" "$file"); then
		echo "FAIL: -n $n $(basename "$file"), through a pipe"
		return 1
	fi
	return 0
}

for file in empty newlines no-final-newline one-line five long-lines block-edges numbers; do
	ok=1
	for n in 0 1 2 3 4 5 6 10 99999 100000 100001; do
		check "$dir/$file" "$n" || { ok=0; failed=1; }
	done
	((ok)) && echo "ok:   $file: 11 line counts, as a file, a redirection and a pipe"
done

if cmp -s <(./my_tail "$dir/numbers") <(tail "$dir/numbers"); then
	echo "ok:   10 lines when -n is not given"
else
	echo "FAIL: the default number of lines"
	failed=1
fi

if command -v strace > /dev/null; then
	seq 1 2000000 > "$dir/big"
	# Only the reads that come after the file is opened: the dynamic loader
	# reads the C library through a descriptor 3 of its own before main().
	strace -e trace=openat,read -o "$dir/trace" ./my_tail -n 10 "$dir/big" > /dev/null
	reads=$(awk '/^openat\(.*big"/ { opened = 1; next } opened && /^read\(3,/ { n++ } END { print n + 0 }' "$dir/trace")
	if ((reads <= 3)); then
		echo "ok:   10 lines of a $(stat -c %s "$dir/big")-byte file: $reads reads of the file"
	else
		echo "FAIL: 10 lines of a large file took $reads reads: is it read from the start?"
		failed=1
	fi
fi

for args in "-n -1" "-n x" "-n 3x"; do
	# shellcheck disable=SC2086 # the arguments are meant to be split
	if ./my_tail $args "$dir/five" > /dev/null 2>&1; then
		echo "FAIL: '$args' was taken for a number of lines"
		failed=1
	fi
done
echo "ok:   3 line counts that are not numbers, refused"

if ./my_tail "$dir/no-such-file" > /dev/null 2>&1; then
	echo "FAIL: a missing file gives exit status 0"
	failed=1
else
	echo "ok:   a missing file is an error"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
