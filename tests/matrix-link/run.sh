#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
flags="-std=c++17 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=address,undefined -I./mock -I../.."
export ASAN_OPTIONS=detect_leaks=0
g++ $flags wire.cpp -o "$dir/wire"
"$dir/wire"
g++ $flags -DESP32 '-DMATRIX_LINK_KEY="host-test-only-key-abcdef"' link.cpp -lcrypto -o "$dir/link"
"$dir/link"
g++ $flags -DESP32 -DNO_KEY_TEST link.cpp -lcrypto -o "$dir/unpaired"
"$dir/unpaired"
