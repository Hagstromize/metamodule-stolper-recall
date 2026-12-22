#!/bin/sh
# Usage: METAMODULE_SDK_DIR=/path/to/metamodule-plugin-sdk tests/run.sh
set -e
cd "$(dirname "$0")/.."
SDK="${METAMODULE_SDK_DIR:-../metamodule-plugin-sdk}"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
${CXX:-g++} -std=c++20 -g -Wall -fsanitize=address,undefined \
	-Isrc -isystem "$SDK/core-interface" -isystem "$SDK/cpputil" -isystem "$SDK" \
	tests/test_module.cc -o "$OUT/test"
"$OUT/test"
