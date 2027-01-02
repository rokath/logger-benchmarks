#!/bin/sh
# SPDX-License-Identifier: MIT

# Decode a Trice transport capture and prove that no record was lost or damaged.
# Usage: ./scripts/check_trice.sh build/native/bench_trice_fast.bin
# The capture comes from running a Trice benchmark with BENCH_CAPTURE=<file>.
# Every case logs the same number of records, so the six message kinds must
# occur equally often, and no other line may appear.
set -eu
# All paths below are relative to the repository root.
cd "$(dirname "$0")/.."

[ $# -eq 1 ] || {
	echo "usage: $0 <capture file>" >&2
	exit 2
}
capture=$1
[ -s "$capture" ] || {
	echo "ERROR: capture $capture is missing or empty; run the benchmark with BENCH_CAPTURE=$capture." >&2
	exit 1
}

exe=
case "$(uname -s)" in MINGW* | MSYS* | CYGWIN*) exe=.exe ;; esac
tool=third_party/trice-tool/trice$exe
[ -x "$tool" ] || {
	echo "ERROR: $tool not found; run ./scripts/fetch.sh first." >&2
	exit 1
}

# Plain text output: no colors, prefixes or timestamps, one message per line.
decoded=$capture.txt
"$tool" log -p FILEBUFFER -args "$capture" -til til.json -li off -pf TCOBS \
	-color off -hs off -prefix off -ts off >"$decoded" 2>&1 || true

# count prints how many decoded lines match the extended regular expression $1.
count() {
	LC_ALL=C grep -a -c -E "$1" "$decoded" || true
}
n_const=$(count '^constant$')
n_value=$(count '^value=-?[0-9]+$')
n_hex=$(count '^hex=[0-9a-f]{8}$')
n_two=$(count '^x=-?[0-9]+ y=-?[0-9]+$')
n_three=$(count '^x=-?[0-9]+ y=-?[0-9]+ z=-?[0-9]+$')
n_text=$(count '^text=pump A$')
n_all=$(LC_ALL=C grep -a -c '' "$decoded" || true)
expected_all=$((n_const * 6))

if [ "$n_const" -gt 0 ] && [ "$n_value" -eq "$n_const" ] && [ "$n_hex" -eq "$n_const" ] &&
	[ "$n_two" -eq "$n_const" ] && [ "$n_three" -eq "$n_const" ] && [ "$n_text" -eq "$n_const" ] &&
	[ "$n_all" -eq "$expected_all" ]; then
	echo "OK: $capture decodes to $n_const complete records per case"
	exit 0
fi
echo "ERROR: $capture does not decode cleanly." >&2
echo "  const=$n_const value=$n_value hex=$n_hex two=$n_two three=$n_three text=$n_text lines=$n_all (expected $expected_all)" >&2
echo "  First unexpected lines of $decoded:" >&2
LC_ALL=C grep -a -v -E '^(constant|value=-?[0-9]+|hex=[0-9a-f]{8}|x=-?[0-9]+ y=-?[0-9]+( z=-?[0-9]+)?|text=pump A)$' "$decoded" | head -n 5 >&2 || true
exit 1
