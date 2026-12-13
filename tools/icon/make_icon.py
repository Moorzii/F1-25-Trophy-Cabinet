"""Trophy Cabinet icon: a flat white trophy cup on near-black, with a thin F1-red base line. 512 x 512.

Run: python3 -I tools/icon/make_icon.py icon.png
"""
import math
import sys

import cairocffi as cairo

S = 512
BG = (0x15 / 255, 0x15 / 255, 0x1E / 255)
WHITE = (1, 1, 1)
RED = (0xE1 / 255, 0x06 / 255, 0x00 / 255)


def cup(c):
    cx = S / 2
    # bowl: flat rim, sides curving into a rounded bottom
    top, rim_w = 118, 214
    c.move_to(cx - rim_w / 2, top)
    c.line_to(cx + rim_w / 2, top)
    c.curve_to(cx + rim_w / 2, 250, cx + 70, 318, cx, 322)
    c.curve_to(cx - 70, 318, cx - rim_w / 2, 250, cx - rim_w / 2, top)
    c.close_path()
    c.fill()
    # handles: open loops either side of the bowl
    c.set_line_width(20)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    for side in (-1, 1):
        x0 = cx + side * (rim_w / 2 - 6)
        c.move_to(x0, 140)
        c.curve_to(x0 + side * 62, 140, x0 + side * 62, 232, x0 - side * 18, 262)
        c.stroke()
    # stem and knot
    c.rectangle(cx - 15, 318, 30, 44)
    c.fill()
    c.rectangle(cx - 34, 350, 68, 14)
    c.fill()
    # plinth
    c.move_to(cx - 62, 364)
    c.line_to(cx + 62, 364)
    c.line_to(cx + 78, 404)
    c.line_to(cx - 78, 404)
    c.close_path()
    c.fill()


def main(out):
    surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, S, S)
    c = cairo.Context(surface)
    c.set_source_rgb(*BG)
    c.paint()
    c.set_source_rgb(*WHITE)
    cup(c)
    # the red base line under the plinth
    c.set_source_rgb(*RED)
    c.rectangle(S / 2 - 120, 424, 240, 10)
    c.fill()
    surface.write_to_png(out)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "icon.png")
