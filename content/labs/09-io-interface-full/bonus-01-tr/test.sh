#!/usr/bin/env bash
#
# Check my_tr against tr, in the C locale, where tr works on bytes too: on
# a text that holds every byte value, so that every entry of the table is
# used; with the sets of the README and with the corner cases of the
# expansion (ranges, escapes, a `-` at either end, a SET2 that is shorter,
# longer, or repeats); on a large input, to cross the buffer; and with the
# sets tr refuses.
#
#     ./test.sh

set -u

export LC_ALL=C

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

{
	for i in $(seq 0 255); do
		# shellcheck disable=SC2059 # the format is the octal escape of the byte
		printf "\\$(printf '%03o' "$i")"
	done
	echo
	echo "The quick brown fox jumps over the lazy dog."
	printf 'tabs\tand\\backslashes\\\n'
	echo "a-b-c, x-y-z"
} > "$dir/input"
seq 1 300000 | tr 0-9 a-j > "$dir/big"

# shellcheck disable=SC1003 # the backslashes are escapes, for my_tr and tr
pairs=(
	'a-z' 'A-Z'
	'A-Za-z' 'N-ZA-Mn-za-m'
	'abc' 'x'
	'abc' 'xyz123'
	'aa' 'xy'
	' ' '\n'
	'\n' ' '
	'\t\\' 'TB'
	'a-' 'xy'
	'-a' 'xy'
	'0-9' '#'
	'a-cx-z' 'A-C'
	'' ''
)

ok=1
for ((i = 0; i < ${#pairs[@]}; i += 2)); do
	set1=${pairs[i]} set2=${pairs[i + 1]}
	if ! cmp -s <(./my_tr "$set1" "$set2" < "$dir/input") <(tr -- "$set1" "$set2" < "$dir/input"); then
		echo "FAIL: '$set1' '$set2': the output differs from tr's"
		failed=1
		ok=0
	fi
done
((ok)) && echo "ok:   $((${#pairs[@]} / 2)) pairs of sets, on all 256 byte values"

if cmp -s <(./my_tr a-j 0-9 < "$dir/big") <(seq 1 300000); then
	echo "ok:   $(stat -c %s "$dir/big") bytes, more than one buffer, translated back"
else
	echo "FAIL: a large input"
	failed=1
fi

# shellcheck disable=SC2018,SC2019 # bytes, under LC_ALL=C, as my_tr does
if cmp -s <(./my_tr a-z A-Z < "$dir/input" | ./my_tr A-Z a-z) <(tr A-Z a-z < "$dir/input"); then
	echo "ok:   in a pipeline, one my_tr after another"
else
	echo "FAIL: in a pipeline"
	failed=1
fi

for args in "z-a x" "abc ''" "a"; do
	# shellcheck disable=SC2086 # the arguments are meant to be split
	if eval ./my_tr $args < /dev/null > /dev/null 2>&1; then
		echo "FAIL: my_tr $args was accepted"
		failed=1
	fi
done
echo "ok:   a backward range, an empty SET2, a missing SET2: refused"

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
