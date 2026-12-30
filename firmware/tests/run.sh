#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/tests" && rmdir "$tmp"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  -Itest_native -I../include test_native/*.cpp ../src/main.cpp -o "$tmp/tests"
"$tmp/tests"
