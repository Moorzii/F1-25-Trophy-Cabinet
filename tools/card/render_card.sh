#!/bin/sh
# Renders build/card_preview.png from the real card_draw.hpp with a cairo stand-in for the overlay.
set -e
cd "$(dirname "$0")/../.."
mkdir -p build
clang++ -std=c++2b -Wall -Wextra -Werror -Itools/card/fake -Inative/src $(pkg-config --cflags cairo) tools/card/render_card.cpp -o build/render_card $(pkg-config --libs cairo)
build/render_card build/card_preview.png "$@"
