#!/usr/bin/env bash
#
# Check the three programs against xxd itself: the dump each of them writes
# has to be, byte for byte, what `xxd <file>` prints.  The sizes are the ones
# that go wrong: nothing at all, one byte, one line exactly, one byte more,
# and the size of a buffer of the C library with a byte less and a byte more.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

for size in 0 1 15 16 17 4095 4096 4097 100000; do
	head -c "$size" /dev/urandom > "$dir/input"
	xxd "$dir/input" > "$dir/expected"

	for program in xxd_stdio xxd_syscall xxd_mmap; do
		rm -f "$dir/output"
		if ! "./$program" "$dir/input" "$dir/output"; then
			echo "FAIL: $program, $size bytes: exit status $?"
			failed=1
		elif ! cmp -s "$dir/expected" "$dir/output"; then
			echo "FAIL: $program, $size bytes: the dump is not the one of xxd"
			failed=1
		fi
	done
	echo "ok:   $size bytes, three programs"
done

# An output file that is longer than the dump has to end up as the dump.
head -c 64 /dev/urandom > "$dir/input"
xxd "$dir/input" > "$dir/expected"
for program in xxd_stdio xxd_syscall xxd_mmap; do
	head -c 100000 /dev/zero > "$dir/output"
	"./$program" "$dir/input" "$dir/output"
	if ! cmp -s "$dir/expected" "$dir/output"; then
		echo "FAIL: $program: an output file that existed was not emptied"
		failed=1
	fi
done
echo "ok:   an output file that existed, three programs"

# A file that is not there is an error, and says so.
for program in xxd_stdio xxd_syscall xxd_mmap; do
	if "./$program" "$dir/missing" "$dir/output" 2> /dev/null; then
		echo "FAIL: $program: no error for an input file that does not exist"
		failed=1
	fi
done
echo "ok:   an input file that does not exist, three programs"

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
