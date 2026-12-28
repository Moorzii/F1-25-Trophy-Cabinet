#!/bin/sh
# Whole races through the real addon source, against a stand-in SDK, with the address and undefined checks on.
set -e
cd "$(dirname "$0")/.."
mkdir -p build
g++ -std=c++23 -g -O1 -D_GLIBCXX_ASSERTIONS -fsanitize=address,undefined -fno-sanitize-recover=undefined -DTC_RELEASE_BUILD -Itests/glue/sdk -Inative/src tests/glue/glue_test.cpp -o build/glue_test
build/glue_test
