#!/bin/sh
# SPDX-License-Identifier: MIT

# Fetch, build and run all native benchmarks; write results/results.csv.
# Usage: ./scripts/run_all.sh
# Requires curl, unzip, CMake 3.16+ and a C compiler. Close other busy programs
# first: the numbers are wall-clock times and react to background load.
set -eu
# All paths below are relative to the repository root.
cd "$(dirname "$0")/.."

command -v cmake >/dev/null 2>&1 || {
	echo "ERROR: cmake is required; install CMake 3.16 or newer." >&2
	exit 1
}

./scripts/fetch.sh

build=build/native
cmake -S native -B "$build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --config Release

# find_bench prints the executable path for $1. Single-config generators put it
# into the build folder, multi-config generators (Visual Studio) into Release/.
find_bench() {
	for candidate in "$build/$1" "$build/$1.exe" "$build/Release/$1.exe" "$build/Release/$1"; do
		if [ -f "$candidate" ]; then
			printf '%s\n' "$candidate"
			return 0
		fi
	done
	echo "ERROR: $1 was not built; looked in $build and $build/Release. Built files:" >&2
	ls "$build" "$build/Release" 2>/dev/null >&2 || true
	exit 1
}

mkdir -p results
out=results/results.csv
benches="bench_trice_fast bench_trice_typical bench_snprintf bench_nanoprintf"
first=$(find_bench bench_trice_fast)
"$first" --header >"$out.part"
for bench in $benches; do
	exe=$(find_bench "$bench")
	echo "Running $bench"
	case "$bench" in
	bench_trice_*)
		# Capture the transport stream and prove afterwards that it decodes.
		# Writing happens in the drain step, outside the timed region.
		BENCH_CAPTURE="$build/$bench.bin" "$exe" >>"$out.part"
		./scripts/check_trice.sh "$build/$bench.bin"
		;;
	*) "$exe" >>"$out.part" ;;
	esac
done
mv "$out.part" "$out"
echo "Wrote $out"
