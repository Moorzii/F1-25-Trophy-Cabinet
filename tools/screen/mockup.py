"""Mockup of the overlay-drawn Trophy Cabinet (approach A). Not shipped code: a picture to agree the look."""
import math
import sys
import cairocffi as cairo

W, H = 1920, 1080
ICONS = '/home/claude/trophy-cabinet/ui/icons/'
BG = '/mnt/user-data/uploads/f81f8aca-image.png'
BOLD, REG = 'Formula1-TV-600_Bold_ Win 0', 'Formula1_CyrGrk-Displ Win 0'
TIER = {'bronze': (0xB0, 0x76, 0x3F), 'silver': (0xC9, 0xCE, 0xD6), 'gold': (0xD9, 0xB2, 0x3A)}
RED = (0xE1, 0x06, 0x00)
HEAD = (0x12, 0x16, 0x20)
ROW = (0x19, 0x21, 0x2E)
SUB = (0xA5, 0xAC, 0xBA)


def c255(t, a=1.0):
    return (t[0] / 255, t[1] / 255, t[2] / 255, a)


def font(c, bold, size):
    c.select_font_face(BOLD if bold else REG, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL)
    c.set_font_size(size)


def text(c, x, y, s, size, col, bold=False, align='l', a=1.0):
    font(c, bold, size)
    xb, yb, w, h, xa, ya = c.text_extents(s)
    if align == 'c':
        x -= xa / 2
    elif align == 'r':
        x -= xa
    c.set_source_rgba(*c255(col, a))
    c.move_to(x, y)
    c.show_text(s)
    return xa


def rect(c, x, y, w, h, col, a=1.0):
    c.set_source_rgba(*c255(col, a))
    c.rectangle(x, y, w, h)
    c.fill()


def icon(c, name, x, y, size, alpha=1.0):
    img = cairo.ImageSurface.create_from_png(ICONS + name + '.png')
    c.save()
    c.translate(x, y)
    c.scale(size / img.get_width(), size / img.get_height())
    c.set_source_surface(img, 0, 0)
    c.paint_with_alpha(alpha)
    c.restore()


def bar(c, x, y, w, h, frac, col):
    rect(c, x, y, w, h, (255, 255, 255), 0.12)
    rect(c, x, y, w * max(0, min(1, frac)), h, col)


def wrap(c, s, size, width, bold=False):
    font(c, bold, size)
    words, lines, cur = s.split(), [], ''
    for wd in words:
        t = (cur + ' ' + wd).strip()
        if c.text_extents(t)[4] > width and cur:
            lines.append(cur)
            cur = wd
        else:
            cur = t
    lines.append(cur)
    return lines


def backdrop(c):
    img = cairo.ImageSurface.create_from_png(BG)
    small = cairo.ImageSurface(cairo.FORMAT_ARGB32, W // 16, H // 16)  # a cheap blur: down, then up
    sc = cairo.Context(small)
    sc.scale(small.get_width() / img.get_width(), small.get_height() / img.get_height())
    sc.set_source_surface(img, 0, 0)
    sc.paint()
    c.save()
    c.scale(16, 16)
    c.set_source_surface(small, 0, 0)
    c.get_source().set_filter(cairo.FILTER_BILINEAR)
    c.paint()
    c.restore()
    rect(c, 0, 0, W, H, (6, 8, 12), 0.80)
    g = cairo.LinearGradient(0, 0, W, 0)
    g.add_color_stop_rgba(0, 0.88, 0.02, 0.0, 0.10)
    g.add_color_stop_rgba(0.5, 0, 0, 0, 0)
    c.set_source(g)
    c.paint()


SECTIONS = [('WINS', 4, 7), ('PERFECTION', 3, 4), ('PLACES', 2, 4), ('MILESTONES', 3, 7), ('RIVALS', 1, 2),
            ('CAREER', 1, 5), ('HALL OF FAME', 0, 1), ('SEASONS', 6, 19)]


def frame(c, selected):
    backdrop(c)
    # header
    text(c, 96, 128, 'TROPHY CABINET', 46, (255, 255, 255), True)
    text(c, 96, 166, 'Your offline achievements, earned on track.', 20, SUB)
    text(c, 1824, 128, '14 / 30', 46, (255, 255, 255), True, 'r')
    text(c, 1824, 166, 'TROPHIES', 18, SUB, True, 'r')
    tx = 1560
    for tier, got, tot in (('gold', 2, 7), ('silver', 5, 12), ('bronze', 7, 11)):
        c.set_source_rgba(*c255(TIER[tier]))
        c.set_line_width(4)
        c.new_sub_path()
        c.arc(tx - 150, 120, 11, 0, 2 * math.pi)
        c.stroke()
        text(c, tx - 132, 128, f'{got}/{tot}', 22, (255, 255, 255), True)
        tx -= 110
    bar(c, 96, 190, 1728, 4, 14 / 30, RED)
    # section list
    y = 236
    for i, (nm, got, tot) in enumerate(SECTIONS):
        sel = nm == selected
        if sel:
            rect(c, 96, y, 340, 72, ROW, 0.96)
            rect(c, 96, y, 5, 72, RED)
        else:
            rect(c, 96, y, 340, 72, HEAD, 0.55)
        text(c, 120, y + 32, nm, 21, (255, 255, 255), True, a=1 if sel else 0.75)
        text(c, 416, y + 32, f'{got} / {tot}', 19, SUB if not sel else (255, 255, 255), False, 'r')
        bar(c, 120, y + 50, 296, 4, got / tot, RED if sel else (150, 150, 160))
        y += 80
    # footer hints
    hx = 1824
    for key, label in (('ESC', 'BACK'), ('LB  RB', 'SECTION'), ('ARROWS', 'MOVE')):
        w = text(c, hx, 1040, label, 20, (255, 255, 255), False, 'r')
        font(c, True, 15)
        kw = c.text_extents(key)[4] + 18
        c.set_source_rgba(1, 1, 1, 0.9)
        c.set_line_width(2)
        c.rectangle(hx - w - 12 - kw, 1019, kw, 28)
        c.stroke()
        text(c, hx - w - 12 - kw / 2, 1039, key, 15, (255, 255, 255), True, 'c')
        hx -= w + kw + 48


def tile(c, x, y, ident, name, status, tier, unlocked, focused, frac=None):
    w, h = 196, 236
    rect(c, x, y, w, h, ROW if unlocked else HEAD, 0.95 if unlocked else 0.75)
    if unlocked:
        rect(c, x, y, w, 4, TIER[tier])
    icon(c, ident, x + (w - 128) / 2, y + 22, 128, 1.0 if unlocked else 0.55)
    nm = name if len(name) < 17 else name
    font(c, True, 18)
    size = 18
    while c.text_extents(nm)[4] > w - 20:
        size -= 1
        font(c, True, size)
    text(c, x + w / 2, y + 180, nm, size, (255, 255, 255), True, 'c', 1 if unlocked else 0.6)
    if frac is not None and not unlocked:
        bar(c, x + 28, y + 202, w - 56, 4, frac, (200, 200, 210))
        text(c, x + w / 2, y + 226, status, 15, SUB, False, 'c')
    else:
        text(c, x + w / 2, y + 212, status, 15, TIER[tier] if unlocked else SUB, False, 'c')
    if focused:
        c.set_source_rgba(1, 1, 1, 1)
        c.set_line_width(3)
        c.rectangle(x - 3, y - 3, w + 6, h + 6)
        c.stroke()


def details(c, ident, name, tier_label, tier, desc, status_lines, unlocked, frac=None, head='SELECTED TROPHY'):
    x, y, w = 1340, 236, 484
    rect(c, x, y, w, 40, HEAD, 0.97)
    rect(c, x, y, 5, 632, TIER[tier] if unlocked else (90, 90, 100))
    text(c, x + 24, y + 27, head, 18, (255, 255, 255))
    rect(c, x, y + 40, w, 592, ROW, 0.96)
    icon(c, ident, x + (w - 220) / 2, y + 74, 220, 1.0 if unlocked else 0.55)
    text(c, x + w / 2, y + 346, name, 36, (255, 255, 255), True, 'c')
    text(c, x + w / 2, y + 382, tier_label, 19, TIER[tier], True, 'c')
    ly = y + 434
    for ln in wrap(c, desc, 22, w - 80):
        text(c, x + w / 2, ly, ln, 22, (225, 228, 235), False, 'c')
        ly += 30
    ly += 26
    if frac is not None:
        bar(c, x + 60, ly - 6, w - 120, 6, frac, RED)
        ly += 30
    for ln, col in status_lines:
        text(c, x + w / 2, ly, ln, 20, col, False, 'c')
        ly += 30


def mock_wins(path):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    c = cairo.Context(s)
    frame(c, 'WINS')
    text(c, 470, 262, 'WINS', 26, (255, 255, 255), True)
    text(c, 1310, 262, '4 OF 7 UNLOCKED', 18, SUB, False, 'r')
    data = [('maiden_win', 'MAIDEN WIN', '13 DEC 2026', 'bronze', True, None),
            ('double_digits', 'DOUBLE DIGITS', '4 / 10', 'silver', False, 0.4),
            ('half_century', 'HALF CENTURY', '4 / 50', 'gold', False, 0.08),
            ('hat_trick', 'HAT-TRICK', '14 DEC 2026', 'silver', True, None),
            ('from_the_back', 'FROM THE BACK', 'LOCKED', 'silver', False, None),
            ('phoenix', 'PHOENIX', '14 DEC 2026', 'bronze', True, None),
            ('rain_master', 'RAIN MASTER', '14 DEC 2026', 'bronze', True, None)]
    for i, (ident, name, st, tier, un, fr) in enumerate(data):
        x = 470 + (i % 4) * 212
        y = 292 + (i // 4) * 262
        tile(c, x, y, f'tc_{ident}_{"lit" if un else "dim"}', name, st, tier, un, i == 3, fr)
    details(c, 'tc_hat_trick_lit', 'HAT-TRICK', 'SILVER TROPHY', 'silver', 'Win three races in a row.',
            [('UNLOCKED 14 DEC 2026', (255, 255, 255)), ('Earned at Interlagos', SUB)], True)
    s.write_to_png(path)


def mock_seasons(path):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    c = cairo.Context(s)
    frame(c, 'SEASONS')
    text(c, 470, 262, 'SEASONS', 26, (255, 255, 255), True)
    text(c, 1310, 262, '6 OF 19 WON, 1 TITLE', 18, SUB, False, 'r')
    won = {2026: 'won', 2025: 'title', 2021: 'won', 2017: 'won', 2012: 'won', 2008: 'won'}
    years = list(range(2026, 2007, -1))
    for i, yr in enumerate(years[:12]):
        x = 470 + (i % 4) * 212
        y = 292 + (i // 4) * 196
        st = won.get(yr)
        w, h = 196, 176
        rect(c, x, y, w, h, ROW if st else HEAD, 0.95 if st else 0.75)
        if st:
            rect(c, x, y, w, 4, TIER['gold'] if st == 'title' else (255, 255, 255))
        icon(c, 'tc_season_' + ('gold' if st == 'title' else 'lit' if st else 'dim'), x + 48, y + 14, 100, 1 if st else 0.55)
        text(c, x + w / 2, y + 140, str(yr), 26, (255, 255, 255), True, 'c', 1 if st else 0.6)
        text(c, x + w / 2, y + 164, 'CHAMPION' if st == 'title' else 'RACE WON' if st else 'NOT WON YET', 14,
             TIER['gold'] if st == 'title' else SUB, False, 'c')
        if yr == 2025:
            c.set_source_rgba(1, 1, 1, 1)
            c.set_line_width(3)
            c.rectangle(x - 3, y - 3, w + 6, h + 6)
            c.stroke()
    text(c, 890, 908, 'MORE BELOW', 15, SUB, False, 'c')
    details(c, 'tc_season_gold', '2025', 'SEASON CHAMPION', 'gold',
            "Win a race in this season to light it. Win its drivers' title for gold.",
            [("DRIVERS' CHAMPION", (255, 255, 255)), ('Career, season 1', SUB)], True, head='SELECTED SEASON')
    s.write_to_png(path)


mock_wins(sys.argv[1])
mock_seasons(sys.argv[2])
