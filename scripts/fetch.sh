#!/bin/sh
# SPDX-License-Identifier: MIT

# Download the pinned inputs from deps.lock into third_party/ and verify them.
# Usage: ./scripts/fetch.sh
# Result: third_party/trice/src, third_party/trice-tool/trice[.exe] and
# third_party/nanoprintf/nanoprintf.h. Existing verified downloads are reused.
set -eu
# All paths below are relative to the repository root.
cd "$(dirname "$0")/.."

lock=deps.lock
dl=third_party/downloads
mkdir -p "$dl"

# fail prints an actionable message and stops the script.
fail() {
	echo "ERROR: $*" >&2
	exit 1
}

command -v curl >/dev/null 2>&1 || fail "curl is required to download the pinned inputs."
command -v unzip >/dev/null 2>&1 || fail "unzip is required to extract the Trice archives."

# sha256_of prints the SHA-256 of one file with whichever tool the host has.
sha256_of() {
	if command -v sha256sum >/dev/null 2>&1; then
		sha256sum "$1" | cut -d ' ' -f 1
	elif command -v shasum >/dev/null 2>&1; then
		shasum -a 256 "$1" | cut -d ' ' -f 1
	else
		fail "sha256sum or shasum is required to verify downloads."
	fi
}

# lock_field prints column $2 (2=version, 3=sha256, 4=url) of entry $1.
lock_field() {
	value=$(awk -v n="$1" -v c="$2" '$1 == n { print $c }' "$lock")
	[ -n "$value" ] || fail "$lock has no entry named '$1'."
	printf '%s\n' "$value"
}

# fetch downloads entry $1 to $2 unless a file with the pinned hash is already there.
# A mismatching download is kept as $2.bad for inspection and stops the script.
fetch() {
	want=$(lock_field "$1" 3)
	if [ -f "$2" ] && [ "$(sha256_of "$2")" = "$want" ]; then
		return 0
	fi
	url=$(lock_field "$1" 4)
	echo "Downloading $1 from $url"
	curl -fsSL -o "$2.part" "$url" || fail "download of $1 failed: $url"
	got=$(sha256_of "$2.part")
	if [ "$got" != "$want" ]; then
		mv "$2.part" "$2.bad"
		fail "SHA-256 mismatch for $1: expected $want, got $got (kept as $2.bad)."
	fi
	mv "$2.part" "$2"
}

# Select the Trice tool archive for this host. The simulated target of the
# benchmark is always the host itself, so host and target detection coincide.
case "$(uname -s)" in
Darwin) os=darwin ;;
Linux) os=linux ;;
MINGW* | MSYS* | CYGWIN*) os=windows ;;
*) fail "unsupported host OS '$(uname -s)'; expected Darwin, Linux or a Windows POSIX shell." ;;
esac
case "$(uname -m)" in
x86_64 | amd64) arch=amd64 ;;
arm64 | aarch64) arch=arm64 ;;
*) fail "unsupported CPU '$(uname -m)'; expected x86_64 or arm64." ;;
esac
tool_entry=trice-tool-$os-$arch
tool_ext=tar.gz
exe=
if [ "$os" = windows ]; then
	tool_ext=zip
	exe=.exe
fi

# 1. Trice target sources: keep only src/ so include paths stay short.
fetch trice-src "$dl/trice-src.zip"
rm -rf third_party/trice third_party/trice-unpack
mkdir -p third_party/trice-unpack
unzip -q -o "$dl/trice-src.zip" -d third_party/trice-unpack
src_dir=$(find third_party/trice-unpack -type d -name src | head -n 1)
[ -n "$src_dir" ] || fail "trice-src archive contains no src/ folder; contents: $(ls -R third_party/trice-unpack | head -n 20)"
mkdir -p third_party/trice
mv "$src_dir" third_party/trice/src
rm -rf third_party/trice-unpack

# 2. Trice tool for this host: needed for 'trice bind' before compiling.
fetch "$tool_entry" "$dl/trice-tool.$tool_ext"
rm -rf third_party/trice-tool third_party/trice-tool-unpack
mkdir -p third_party/trice-tool-unpack
if [ "$tool_ext" = zip ]; then
	unzip -q -o "$dl/trice-tool.zip" -d third_party/trice-tool-unpack
else
	tar -xzf "$dl/trice-tool.tar.gz" -C third_party/trice-tool-unpack
fi
tool=$(find third_party/trice-tool-unpack -type f -name "trice$exe" | head -n 1)
[ -n "$tool" ] || fail "$tool_entry archive contains no trice$exe; contents: $(ls -R third_party/trice-tool-unpack | head -n 20)"
mkdir -p third_party/trice-tool
mv "$tool" "third_party/trice-tool/trice$exe"
chmod +x "third_party/trice-tool/trice$exe"
rm -rf third_party/trice-tool-unpack

# 3. nanoprintf is a single header.
mkdir -p third_party/nanoprintf
fetch nanoprintf third_party/nanoprintf/nanoprintf.h

echo "Fetched: trice $(lock_field trice-src 2), $tool_entry, nanoprintf $(lock_field nanoprintf 2)"
