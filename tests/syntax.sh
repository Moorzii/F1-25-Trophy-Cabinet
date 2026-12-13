#!/bin/sh
# Compile-check the addon against the Swofty SDK with zig (pip install --break-system-packages ziglang), the
# same compiler and target as BUILD_TEST.bat, for the test and release flavours. Pass --dll to also link
# build/trophy_cabinet.dll.
set -e
cd "$(dirname "$0")/.."
ZIG="python3 -m ziglang"
FLAGS="-target x86_64-windows-gnu -std=c++23 -Wall -Wextra -Werror -Inative/include -Inative/src"
for FLAVOUR in -DTC_TEST_BUILD -DTC_RELEASE_BUILD; do
mkdir -p build
$ZIG c++ $FLAGS $FLAVOUR -c native/src/trophy_cabinet.cpp -o build/check$FLAVOUR.o
done
if [ "$1" = "--dll" ]; then
mkdir -p build
$ZIG c++ $FLAGS -DTC_RELEASE_BUILD -O2 -shared native/src/trophy_cabinet.cpp -o build/trophy_cabinet.dll
echo "dll ok: build/trophy_cabinet.dll"
fi
echo "syntax ok (test and release builds)"
