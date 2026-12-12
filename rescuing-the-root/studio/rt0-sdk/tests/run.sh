#!/bin/sh
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
for t in test_engine test_hardware;do
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror "$t.cpp" -o "$d/$t"
    "$d/$t"
done
