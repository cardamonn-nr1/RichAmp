#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 build.py
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
clang -fshort-wchar -fms-extensions -fno-builtin -Wno-ignored-attributes -ffunction-sections -fdata-sections -O1 -Wl,--gc-sections test_setup.c -o "$out/test"
"$out/test"
clang -fshort-wchar -fms-extensions -fno-builtin -Wno-ignored-attributes -ffunction-sections -fdata-sections -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -Wl,--gc-sections test_setup.c -o "$out/san"
"$out/san"
