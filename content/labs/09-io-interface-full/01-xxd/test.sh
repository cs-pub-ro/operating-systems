#!/usr/bin/env bash
#
# Check my_xxd against xxd, byte for byte: on files of every size from 0 to
# 33 bytes, so that every way a last line can be short is met; on a file of
# all 256 byte values, so that every byte is classed as printable or not; on
# a binary and on a large text file; and on standard input, from a file and
# from a pipe that delivers the bytes in pieces, which is where a single
# read() per line goes wrong.
#
#     ./test.sh

set -u

if ! command -v xxd > /dev/null; then
	echo "FAILED: xxd is not installed, and it is the reference"
	exit 1
fi

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

same() {
	local what=$1 file=$2

	if cmp -s <(./my_xxd "$file") <(xxd "$file"); then
		return 0
	fi
	echo "FAIL: $what: the dump differs from xxd's"
	diff <(./my_xxd "$file") <(xxd "$file") | head -n 6
	failed=1
	return 1
}

ok=1
for size in $(seq 0 33); do
	head -c "$size" /dev/urandom > "$dir/f$size"
	same "$size random bytes" "$dir/f$size" || ok=0
done
((ok)) && echo "ok:   files of 0 to 33 random bytes"

for i in $(seq 0 255); do
	# shellcheck disable=SC2059 # the format is the octal escape of the byte
	printf "\\$(printf '%03o' "$i")"
done > "$dir/all-bytes"
same "all 256 byte values" "$dir/all-bytes" && echo "ok:   all 256 byte values"

head -c 100003 /dev/urandom > "$dir/binary"
same "100003 random bytes" "$dir/binary" && echo "ok:   100003 random bytes"

seq 1 200000 > "$dir/text"
same "a text file of $(stat -c %s "$dir/text") bytes" "$dir/text" && echo "ok:   a text file of $(stat -c %s "$dir/text") bytes"

if cmp -s <(./my_xxd < "$dir/text") <(xxd < "$dir/text"); then
	echo "ok:   standard input, from a file"
else
	echo "FAIL: standard input, from a file"
	failed=1
fi

pieces() {
	printf 'abc'
	sleep 0.2
	printf 'defghijklmnopqrstuvwxyz'
	sleep 0.2
	printf '0123456789'
}
if cmp -s <(pieces | ./my_xxd) <(pieces | xxd); then
	echo "ok:   standard input, from a pipe that delivers the bytes in three pieces"
else
	echo "FAIL: a pipe that delivers the bytes in pieces: short reads make short lines"
	failed=1
fi

if ./my_xxd "$dir/no-such-file" > /dev/null 2>&1; then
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
