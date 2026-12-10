#!/bin/sh
# Run from anywhere: moves to the project root first.
cd "$(dirname "$0")/.." || exit 1

mkdir -p build

echo "== common library test =="
gcc -Wall -Wextra -std=c99 -g -Icommon \
    tests/common_test.c common/util.c common/vec.c \
    -o build/common_test || exit 1
./build/common_test || exit 1

echo
echo "All tests passed."
