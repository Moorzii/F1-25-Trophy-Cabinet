"""Draws the cabinet's tile icons: one glyph per trophy in two states, and the season laurel in three.

Each icon is 256x256 with a transparent background, like the game's own Settings category icons: a flat white
glyph centred inside a ring.
- lit:  white glyph, ring in the trophy's tier colour (bronze, silver or gold);
- dim:  glyph and ring at 30% white, no tier colour (a locked trophy);
- season: laurel in dim, lit (white) and gold.

Usage: python3 -I tools/icon/make_icons.py [out_dir=ui/icons] [--sheet build/icons_sheet.png]
Reads the trophy ids and tiers from native/src/catalogue.hpp, so the icons always match the catalogue.
"""
import math
import os
import re
import sys

import cairocffi as cairo

S = 256
C = S / 2
RING_R = 112
RING_W = 12
LINE = 13  # glyph stroke width
TIER = {'bronze': (0xB0, 0x76, 0x3F), 'silver': (0xC9, 0xCE, 0xD6), 'gold': (0xD9, 0xB2, 0x3A)}
DIM = 0.30
FONT = 'DejaVu Sans'


def rgb(t):
    return tuple(v / 255 for v in t)


# ---- glyph helpers (all in a 256 box, centred on 128,128, inside the ring) ----------------------------------

def stroke(c):
    c.set_line_width(LINE)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.stroke()


def text(c, s, size, y=C, x=C):
    c.select_font_face(FONT, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    c.set_font_size(size)
    xb, yb, w, h, _, _ = c.text_extents(s)
    c.move_to(x - w / 2 - xb, y - h / 2 - yb)
    c.show_text(s)


def star(c, cx, cy, r_out, r_in, points=5, rot=-math.pi / 2):
    for i in range(points * 2):
        r = r_out if i % 2 == 0 else r_in
        a = rot + i * math.pi / points
        (c.move_to if i == 0 else c.line_to)(cx + r * math.cos(a), cy + r * math.sin(a))
    c.close_path()
    c.fill()


def cup(c, cx, cy, s=1.0):
    # a trophy cup: bowl, handles, stem and base
    c.save()
    c.translate(cx, cy)
    c.scale(s, s)
    c.move_to(-34, -42)
    c.line_to(34, -42)
    c.curve_to(34, 2, 18, 14, 0, 14)
    c.curve_to(-18, 14, -34, 2, -34, -42)
    c.close_path()
    c.fill()
    c.set_line_width(9)
    c.arc(-34, -24, 14, math.pi / 2, 3 * math.pi / 2)
    c.stroke()
    c.arc(34, -24, 14, -math.pi / 2, math.pi / 2)
    c.stroke()
    c.rectangle(-6, 12, 12, 18)
    c.fill()
    c.rectangle(-24, 30, 48, 12)
    c.fill()
    c.restore()


def flag(c, x, y, w, h, n=4):
    # chequered flag on a pole
    c.set_line_width(8)
    c.move_to(x, y - 8)
    c.line_to(x, y + h + 40)
    c.stroke()
    cw, ch = w / n, h / 3
    for i in range(n):
        for j in range(3):
            if (i + j) % 2 == 0:
                c.rectangle(x + 4 + i * cw, y + j * ch, cw, ch)
    c.fill()
    c.set_line_width(4)
    c.rectangle(x + 4, y, w, h)
    c.stroke()


def laurel_side(c, sign):
    # one branch of a laurel: an arc with leaves
    for k in range(6):
        a = math.radians(120 + k * 22) if sign < 0 else math.radians(60 - k * 22)
        r = 70
        x, y = C + r * math.cos(a), C + 14 + r * math.sin(a) * 0.95
        c.save()
        c.translate(x, y)
        c.rotate(a + (math.pi / 2 if sign < 0 else -math.pi / 2) + sign * 0.5)
        c.scale(1, 0.45)
        c.arc(0, 0, 17, 0, 2 * math.pi)
        c.restore()
        c.fill()


def laurel(c):
    laurel_side(c, -1)
    laurel_side(c, 1)
    star(c, C, C - 6, 26, 11)


# ---- one glyph per trophy -----------------------------------------------------------------------------------

def g_maiden_win(c):
    flag(c, 82, 72, 96, 60)


def g_double_digits(c):
    text(c, '10', 92)


def g_half_century(c):
    text(c, '50', 92)


def g_hat_trick(c):
    for k, y in enumerate((88, 128, 168)):
        c.move_to(88, y + 14)
        c.line_to(128, y - 16)
        c.line_to(168, y + 14)
        stroke(c)


def g_from_the_back(c):
    c.move_to(C, 186)
    c.line_to(C, 82)
    stroke(c)
    c.move_to(96, 112)
    c.line_to(C, 76)
    c.line_to(160, 112)
    stroke(c)
    for x in (84, 172):
        c.arc(x, 182, 9, 0, 2 * math.pi)
        c.fill()


def g_phoenix(c):
    # a flame
    c.move_to(C, 62)
    c.curve_to(170, 104, 182, 150, 160, 178)
    c.curve_to(146, 196, 110, 196, 96, 178)
    c.curve_to(76, 152, 92, 122, 108, 110)
    c.curve_to(106, 136, 118, 146, 126, 146)
    c.curve_to(120, 116, 122, 88, C, 62)
    c.close_path()
    c.fill()


def g_rain_master(c):
    c.move_to(C, 64)
    c.curve_to(150, 104, 172, 128, 172, 152)
    c.arc(C, 152, 44, 0, math.pi)
    c.curve_to(84, 128, 106, 104, C, 64)
    c.close_path()
    c.fill()


def g_grand_slam(c):
    star(c, C, 126, 66, 28, points=4, rot=-math.pi / 2)
    for x, y in ((80, 80), (176, 80), (80, 176), (176, 176)):
        c.arc(x, y, 8, 0, 2 * math.pi)
        c.fill()


def g_lights_to_flag(c):
    c.set_line_width(6)
    c.rectangle(66, 96, 124, 64)
    c.stroke()
    for i in range(5):
        c.arc(82 + i * 23, 128, 9, 0, 2 * math.pi)
        c.fill()


def g_clean_sheet(c):
    c.move_to(C, 64)
    c.line_to(180, 84)
    c.curve_to(180, 140, 160, 176, C, 196)
    c.curve_to(96, 176, 76, 140, 76, 84)
    c.close_path()
    c.set_line_width(10)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.stroke()
    c.move_to(104, 130)
    c.line_to(122, 150)
    c.line_to(156, 110)
    stroke(c)


def g_purple_patch(c):
    c.set_line_width(11)
    c.arc(C, 138, 52, 0, 2 * math.pi)
    c.stroke()
    c.rectangle(116, 66, 24, 14)
    c.fill()
    c.move_to(C, 138)
    c.line_to(C, 104)
    stroke(c)
    c.move_to(C, 138)
    c.line_to(152, 150)
    stroke(c)


def g_monaco_crown(c):
    c.move_to(74, 170)
    c.line_to(74, 96)
    c.line_to(102, 126)
    c.line_to(C, 82)
    c.line_to(154, 126)
    c.line_to(182, 96)
    c.line_to(182, 170)
    c.close_path()
    c.fill()
    for x, y in ((74, 90), (C, 76), (182, 90)):
        c.arc(x, y, 9, 0, 2 * math.pi)
        c.fill()


def g_globetrotter(c):
    c.set_line_width(9)
    c.arc(C, C, 58, 0, 2 * math.pi)
    c.stroke()
    c.save()
    c.translate(C, C)
    c.scale(0.45, 1)
    c.arc(0, 0, 58, 0, 2 * math.pi)
    c.restore()
    c.stroke()
    for y in (-26, 0, 26):
        w = math.sqrt(58 ** 2 - y ** 2)
        c.move_to(C - w, C + y)
        c.line_to(C + w, C + y)
        c.stroke()


def g_grand_tour(c):
    c.move_to(C, 192)
    c.curve_to(96, 150, 84, 126, 84, 108)
    c.arc(C, 108, 44, math.pi, 2 * math.pi)
    c.curve_to(172, 126, 160, 150, C, 192)
    c.close_path()
    c.fill()
    c.set_operator(cairo.OPERATOR_CLEAR)
    c.arc(C, 108, 17, 0, 2 * math.pi)
    c.fill()
    c.set_operator(cairo.OPERATOR_OVER)


def g_time_traveller(c):
    c.move_to(88, 70)
    c.line_to(168, 70)
    c.line_to(C, 128)
    c.line_to(168, 186)
    c.line_to(88, 186)
    c.line_to(C, 128)
    c.close_path()
    c.set_line_width(9)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.stroke()
    c.move_to(104, 178)
    c.line_to(152, 178)
    c.line_to(C, 152)
    c.close_path()
    c.fill()


def g_centurion(c):
    text(c, '100', 70)


def g_podium_collector(c):
    c.rectangle(106, 100, 44, 88)
    c.rectangle(62, 132, 44, 56)
    c.rectangle(150, 150, 44, 38)
    c.fill()
    star(c, C, 80, 16, 7)


def g_iron_man(c):
    c.save()
    c.translate(C, C)
    for i in range(6):
        a = math.pi / 6 + i * math.pi / 3
        (c.move_to if i == 0 else c.line_to)(62 * math.cos(a), 62 * math.sin(a))
    c.close_path()
    c.restore()
    c.set_line_width(12)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.stroke()
    c.arc(C, C, 22, 0, 2 * math.pi)
    c.set_line_width(12)
    c.stroke()


def g_survivor(c):
    c.set_line_width(18)
    c.arc(C, C, 52, 0, 2 * math.pi)
    c.stroke()
    c.set_line_width(6)
    c.arc(C, C, 22, 0, 2 * math.pi)
    c.stroke()
    for i in range(5):
        a = -math.pi / 2 + i * 2 * math.pi / 5
        c.move_to(C + 22 * math.cos(a), C + 22 * math.sin(a))
        c.line_to(C + 40 * math.cos(a), C + 40 * math.sin(a))
        c.stroke()


def g_leader_of_the_pack(c):
    text(c, 'P1', 84)


def g_charge(c):
    for y in (112, 160):
        c.move_to(86, y)
        c.line_to(C, y - 40)
        c.line_to(170, y)
        stroke(c)


def g_last_lap_hero(c):
    c.move_to(144, 62)
    c.line_to(90, 138)
    c.line_to(124, 138)
    c.line_to(110, 196)
    c.line_to(168, 114)
    c.line_to(134, 114)
    c.close_path()
    c.fill()


def g_teammate_destroyer(c):
    text(c, 'VS', 84)


def g_journeyman(c):
    c.rectangle(70, 100, 116, 80)
    c.fill()
    c.set_line_width(10)
    c.rectangle(106, 76, 44, 28)
    c.stroke()
    c.set_operator(cairo.OPERATOR_CLEAR)
    c.rectangle(70, 128, 116, 8)
    c.fill()
    c.set_operator(cairo.OPERATOR_OVER)


def g_rookie_sensation(c):
    star(c, C, 132, 66, 27)


def g_back_to_back(c):
    cup(c, 98, 128, 0.72)
    cup(c, 158, 128, 0.72)


def g_world_champion(c):
    cup(c, C, 128, 1.15)


def g_giant_killer(c):
    for i, h in enumerate((96, 64, 36)):
        c.rectangle(74 + i * 40, 184 - h, 28, h)
    c.fill()
    c.move_to(80, 100)
    c.line_to(176, 70)
    stroke(c)
    c.move_to(160, 62)
    c.line_to(180, 69)
    c.line_to(168, 88)
    stroke(c)


def g_constructors_champion(c):
    c.save()
    c.translate(C, C)
    c.rotate(-math.pi / 4)
    c.rectangle(-10, -40, 20, 92)
    c.fill()
    c.set_line_width(16)
    c.arc(0, -52, 26, math.radians(-50), math.radians(230))
    c.stroke()
    c.restore()


def g_hall_of_fame(c):
    c.rectangle(80, 72, 96, 14)
    c.rectangle(72, 176, 112, 14)
    for x in (88, 120, 152):
        c.rectangle(x, 92, 16, 80)
    c.fill()
    c.move_to(72, 72)
    c.line_to(C, 48)
    c.line_to(184, 72)
    c.close_path()
    c.fill()


# ---- 1.1 ----------------------------------------------------------------------------------------------------

def g_pole_sitter(c):
    # a "1" in a grid box
    c.set_line_width(9)
    c.move_to(82, 90)
    c.line_to(82, 178)
    c.line_to(174, 178)
    c.line_to(174, 90)
    c.stroke()
    text(c, '1', 84, y=128)


def g_unstoppable(c):
    # an endless loop
    c.set_line_width(13)
    c.move_to(C, C)
    c.curve_to(150, 96, 192, 96, 192, C)
    c.curve_to(192, 160, 150, 160, C, C)
    c.curve_to(106, 96, 64, 96, 64, C)
    c.curve_to(64, 160, 106, 160, C, C)
    c.close_path()
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.stroke()


def g_storm_chaser(c):
    # a cloud with rain: one path, filled once, so the dim state has no seams
    c.new_path()
    for x, y, r in ((100, 118, 28), (136, 102, 36), (164, 124, 24)):
        c.new_sub_path()
        c.arc(x, y, r, 0, 2 * math.pi)
    c.rectangle(84, 118, 98, 30)
    c.set_fill_rule(cairo.FILL_RULE_WINDING)
    c.fill()
    for x in (98, 128, 158):
        c.move_to(x, 166)
        c.line_to(x - 10, 190)
    stroke(c)


def g_clean_streak(c):
    # three ticks in a row
    for x in (70, 116, 162):
        c.move_to(x - 4, 130)
        c.line_to(x + 10, 146)
        c.line_to(x + 30, 112)
        c.set_line_width(11)
        c.set_line_cap(cairo.LINE_CAP_ROUND)
        c.set_line_join(cairo.LINE_JOIN_ROUND)
        c.stroke()


def g_hometown_hero(c):
    # a house
    c.move_to(C, 66)
    c.line_to(188, 122)
    c.line_to(172, 122)
    c.line_to(172, 188)
    c.line_to(84, 188)
    c.line_to(84, 122)
    c.line_to(68, 122)
    c.close_path()
    c.fill()
    c.set_operator(cairo.OPERATOR_CLEAR)
    c.rectangle(114, 144, 28, 44)
    c.fill()
    c.set_operator(cairo.OPERATOR_OVER)


def g_podium_run(c):
    # three medals in a row
    for x in (82, C, 174):
        c.move_to(x - 12, 82)
        c.line_to(x, 122)
        c.line_to(x + 12, 82)
        c.set_line_width(7)
        c.set_line_join(cairo.LINE_JOIN_ROUND)
        c.stroke()
        c.arc(x, 146, 19, 0, 2 * math.pi)
        c.fill()


def g_comeback_kid(c):
    # a U-turn arrow
    c.move_to(96, 186)
    c.line_to(96, 116)
    c.arc(C, 116, 32, math.pi, 0)
    c.line_to(160, 150)
    stroke(c)
    c.move_to(136, 136)
    c.line_to(160, 164)
    c.line_to(184, 136)
    stroke(c)


def g_marathon_man(c):
    text(c, '300', 62, y=118)
    text(c, 'KM', 30, y=166)


def g_lone_wolf(c):
    # a wolf's head, from plain shapes
    c.move_to(80, 70)
    c.line_to(108, 100)
    c.line_to(148, 100)
    c.line_to(176, 70)
    c.line_to(180, 128)
    c.line_to(C, 196)
    c.line_to(76, 128)
    c.close_path()
    c.fill()
    c.set_operator(cairo.OPERATOR_CLEAR)
    for x in (106, 150):
        c.move_to(x - 12, 128)
        c.line_to(x + 12, 128)
        c.line_to(x, 138)
        c.close_path()
        c.fill()
    c.set_operator(cairo.OPERATOR_OVER)


def g_loyalty(c):
    # a heart
    c.move_to(C, 186)
    c.curve_to(64, 140, 66, 82, 100, 78)
    c.curve_to(116, 76, 126, 88, C, 98)
    c.curve_to(130, 88, 140, 76, 156, 78)
    c.curve_to(190, 82, 192, 140, C, 186)
    c.close_path()
    c.fill()


GLYPHS = {k[2:]: v for k, v in globals().items() if k.startswith('g_')}


def catalogue(path='native/src/catalogue.hpp'):
    text_ = open(path, encoding='utf-8').read()
    rows = re.findall(r'\{"([a-z_]+)", "[^"]+",\s*"[^"]+",\s*Category::\w+,\s*\d+,\s*Tier::(\w+)\}', text_)
    assert len(rows) == 40, f'expected 40 trophies, found {len(rows)}'
    return rows


def draw(glyph, ring_rgb, glyph_alpha, ring_alpha):
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, S, S)
    c = cairo.Context(surf)
    c.set_source_rgba(*ring_rgb, ring_alpha)
    c.set_line_width(RING_W)
    c.arc(C, C, RING_R, 0, 2 * math.pi)
    c.stroke()
    c.set_source_rgba(1, 1, 1, glyph_alpha)
    glyph(c)
    return surf


def main(out='ui/icons', sheet=None):
    os.makedirs(out, exist_ok=True)
    made = []
    for tid, tier in catalogue():
        g = GLYPHS[tid]
        for state, surf in (('lit', draw(g, rgb(TIER[tier]), 1.0, 1.0)), ('dim', draw(g, (1, 1, 1), DIM, DIM))):
            path = os.path.join(out, f'tc_{tid}_{state}.png')
            surf.write_to_png(path)
            made.append(path)
    for state, ring, a in (('dim', (1, 1, 1), DIM), ('lit', (1, 1, 1), 1.0), ('gold', rgb(TIER['gold']), 1.0)):
        surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, S, S)
        c = cairo.Context(surf)
        c.set_source_rgba(*ring, a)
        c.set_line_width(RING_W)
        c.arc(C, C, RING_R, 0, 2 * math.pi)
        c.stroke()
        c.set_source_rgba(*(ring if state == 'gold' else (1, 1, 1)), a)
        laurel(c)
        path = os.path.join(out, f'tc_season_{state}.png')
        surf.write_to_png(path)
        made.append(path)
    print(f'{len(made)} icons in {out}')
    if sheet:
        cols, cell = 10, 140
        rows_n = math.ceil(len(made) / cols)
        sh = cairo.ImageSurface(cairo.FORMAT_ARGB32, cols * cell, rows_n * cell)
        c = cairo.Context(sh)
        c.set_source_rgb(0x15 / 255, 0x15 / 255, 0x1E / 255)
        c.paint()
        for i, p in enumerate(made):
            img = cairo.ImageSurface.create_from_png(p)
            c.save()
            c.translate((i % cols) * cell + 6, (i // cols) * cell + 6)
            c.scale(128 / S, 128 / S)
            c.set_source_surface(img, 0, 0)
            c.paint()
            c.restore()
        os.makedirs(os.path.dirname(sheet) or '.', exist_ok=True)
        sh.write_to_png(sheet)
        print('sheet:', sheet)


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    sheet = sys.argv[sys.argv.index('--sheet') + 1] if '--sheet' in sys.argv else None
    if sheet in args:
        args.remove(sheet)
    main(*(args or ['ui/icons']), sheet=sheet)
