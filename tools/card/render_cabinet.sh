#!/bin/sh
# Renders build/cabinet_wins.png and build/cabinet_seasons.png from the real cabinet_draw.hpp (cairo stand-in).
set -e
cd "$(dirname "$0")/../.."
mkdir -p build
clang++ -std=c++2b -Wall -Wextra -Werror -Itools/card/fake -Inative/src $(pkg-config --cflags cairo) tools/card/render_cabinet.cpp -o build/render_cabinet $(pkg-config --libs cairo)
build/render_cabinet build/cabinet_wins.png build/cabinet_seasons.png "$@"
