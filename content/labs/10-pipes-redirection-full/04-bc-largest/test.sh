#!/usr/bin/env bash
#
# Check every result the program prints against bc run from here, and the
# formula it picks against the largest of them.  The program must also end:
# a pipe end left open makes it wait for ever.
#
#     ./test.sh

set -u

failed=0
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT

ok() {
	echo "ok:   $1"
}

fail() {
	echo "FAIL: $1"
	failed=1
}

if ! timeout 10 ./largest > "$dir/output"; then
	fail "exit status $? (124 means that it did not end in 10 seconds)"
fi

count=0
best=
max=
while IFS= read -r line; do
	[[ $line == *" = "* ]] || continue
	formula=${line%% = *}
	formula=${formula%"${formula##*[![:space:]]}"}
	value=${line##* = }
	expected=$(printf '%.4f' "$(echo "$formula" | bc -l)")
	count=$((count + 1))
	if [[ $value != "$expected" ]]; then
		fail "$formula: the program printed $value, bc says $expected"
	fi
	if [[ -z $max ]] || (( $(echo "$expected > $max" | bc -l) )); then
		max=$expected
		best=$formula
	fi
done < "$dir/output"

if [[ $count -eq 8 ]]; then
	ok "eight formulas, eight results"
else
	fail "$count results in the output, for eight formulas"
fi

if [[ $(tail -n 1 "$dir/output") == "the largest: $best" ]]; then
	ok "the largest: $best"
else
	fail "expected '$best', the program said: $(tail -n 1 "$dir/output")"
fi

if pgrep -x bc -P $$ > /dev/null; then
	fail "a bc process was left behind"
else
	ok "no bc process left behind"
fi

if ((failed)); then
	echo "FAILED"
	exit 1
fi
echo "PASSED"
