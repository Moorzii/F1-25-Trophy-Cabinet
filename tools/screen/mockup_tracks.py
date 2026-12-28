"""Mockup of the 1.2 TRACKS section and the NEXT UP card. Not shipped code: pictures to agree the look."""
import sys, math
src = open(__file__.replace('mockup_tracks.py', 'mockup.py')).read().rsplit('mock_wins(sys.argv[1])', 1)[0]
exec(src)

SECS = [('WINS', 6, 10), ('PERFECTION', 3, 5), ('PLACES', 2, 5), ('MILESTONES', 4, 10), ('RIVALS', 1, 4),
        ('CAREER', 1, 5), ('HALL OF FAME', 0, 1), ('SEASONS', 6, 19), ('TRACKS', None, '14 TRACKS'),
        ('STATS', None, '48 RACES')]


def header(c):
    backdrop(c)
    text(c, 96, 128, 'TROPHY CABINET', 46, (255, 255, 255), True)
    text(c, 96, 166, 'Your offline achievements, earned on track.', 20, SUB)
    text(c, 1824, 128, '19 / 40', 46, (255, 255, 255), True, 'r')
    text(c, 1824, 166, 'TROPHIES', 18, SUB, True, 'r')
    tx = 1560
    for tier, got, tot in (('gold', 3, 9), ('silver', 8, 18), ('bronze', 8, 13)):
        c.set_source_rgba(*c255(TIER[tier])); c.set_line_width(4); c.new_sub_path()
        c.arc(tx - 150, 120, 11, 0, 2 * math.pi); c.stroke()
        text(c, tx - 132, 128, f'{got}/{tot}', 22, (255, 255, 255), True)
        tx -= 110
    bar(c, 96, 190, 1728, 4, 19 / 40, RED)
    y = 236
    for nm, got, tot in SECS:
        sel = nm == 'TRACKS'
        rect(c, 96, y, 340, 64, ROW if sel else HEAD, 0.96 if sel else 0.55)
        if sel:
            rect(c, 96, y, 5, 64, RED)
        text(c, 120, y + 30, nm, 21, (255, 255, 255), True, a=1 if sel else 0.75)
        if got is None:
            text(c, 416, y + 30, tot, 17, (255, 255, 255) if sel else SUB, False, 'r')
            rect(c, 120, y + 46, 296, 4, RED if sel else (150, 150, 160), 1.0)
        else:
            text(c, 416, y + 30, f'{got} / {tot}', 19, SUB, False, 'r')
            bar(c, 120, y + 46, 296, 4, got / tot, (150, 150, 160))
        y += 72
    hx = 1824
    for key, label in (('ESC', 'BACK'), ('LB  RB', 'SECTION'), ('ARROWS', 'MOVE')):
        w = text(c, hx, 1040, label, 20, (255, 255, 255), False, 'r')
        font(c, True, 15); kw = c.text_extents(key)[4] + 18
        c.set_source_rgba(1, 1, 1, 0.9); c.set_line_width(2); c.rectangle(hx - w - 12 - kw, 1019, kw, 28); c.stroke()
        text(c, hx - w - 12 - kw / 2, 1039, key, 15, (255, 255, 255), True, 'c')
        hx -= w + kw + 48


TRACKS = [('SILVERSTONE', 9, 4, 6, 1), ('BRAZIL', 7, 5, 6, 1), ('MONZA', 6, 3, 4, 1), ('SPA FRANCORCHAMPS', 5, 1, 3, 1),
          ('SUZUKA', 4, 2, 3, 1), ('MELBOURNE', 3, 1, 2, 1), ('BAHRAIN', 3, 0, 1, 2), ('MONACO', 2, 1, 1, 1),
          ('SHANGHAI', 2, 0, 0, 5), ('IMOLA', 2, 0, 1, 3), ('TEXAS', 2, 0, 0, 7), ('ZANDVOORT', 1, 0, 0, 9)]


def tracks(path):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H); c = cairo.Context(s)
    header(c)
    text(c, 470, 262, 'TRACKS', 26, (255, 255, 255), True)
    text(c, 1310, 262, '14 RACED, 8 WON AT', 18, SUB, False, 'r')
    sel = 1
    for i, (nm, races, wins, pods, best) in enumerate(TRACKS):
        x = 470 + (i % 4) * 212; y = 292 + (i // 4) * 188
        rect(c, x, y, 196, 172, ROW, 0.96)
        rect(c, x, y, 196, 3, TIER['gold'] if wins else ((255, 255, 255) if pods else (120, 120, 130)), 0.9)
        size = 20 if len(nm) <= 11 else 16
        text(c, x + 98, y + 40, nm, size, (255, 255, 255), True, 'c')
        text(c, x + 98, y + 104, str(wins), 52, (255, 255, 255) if wins else SUB, True, 'c')
        text(c, x + 98, y + 128, 'WINS' if wins != 1 else 'WIN', 15, SUB, True, 'c')
        text(c, x + 98, y + 156, f'{races} RACE{"" if races == 1 else "S"}   BEST P{best}', 15, SUB, False, 'c')
        if i == sel:
            c.set_source_rgba(1, 1, 1, 1); c.set_line_width(3); c.rectangle(x - 1.5, y - 1.5, 199, 175); c.stroke()
    text(c, 890, 902, 'MORE BELOW  (CLICK)', 16, SUB, False, 'c')
    x, y, w = 1340, 236, 484
    rect(c, x, y, w, 40, HEAD, 0.97); rect(c, x, y, 5, 632, TIER['gold'])
    text(c, x + 24, y + 27, 'SELECTED TRACK', 18, (255, 255, 255))
    rect(c, x, y + 40, w, 592, ROW, 0.96)
    text(c, x + w / 2, y + 120, 'BRAZIL', 50, (255, 255, 255), True, 'c')
    text(c, x + w / 2, y + 160, 'YOUR BEST TRACK', 20, TIER['gold'], True, 'c')
    rows = [('RACES', '7'), ('WINS', '5'), ('PODIUMS', '6'), ('BEST FINISH', 'P1'), ('POLES', '3'), ('LAPS LED', '41')]
    for i, (k, v) in enumerate(rows):
        ry = y + 210 + i * 40
        text(c, x + 40, ry, k, 18, SUB, True); text(c, x + w - 40, ry, v, 20, (255, 255, 255), True, 'r')
        rect(c, x + 40, ry + 12, w - 80, 1, (255, 255, 255), 0.08)
    text(c, x + 40, y + 474, 'LAST TIME', 18, SUB, True)
    text(c, x + 40, y + 504, 'P1 from P8 in the wet, 17 Dec 2026', 20, (230, 232, 238))
    text(c, x + 40, y + 552, 'EARNED HERE', 18, SUB, True)
    text(c, x + 40, y + 582, 'Rain Master, Hat-Trick', 20, (230, 232, 238))
    s.write_to_png(path)


def card(path):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H); c = cairo.Context(s)
    backdrop(c)
    rect(c, 0, 0, W, H, (40, 44, 52), 0.55)
    text(c, W / 2, 500, '(race celebration)', 30, SUB, False, 'c')
    x, y, w, h = 1430, 778, 453, 112
    rect(c, x, y, w, 36, (20, 28, 48), 0.97); rect(c, x, y + 36, w, h - 36, (24, 30, 42), 0.96)
    rect(c, x, y, 5, h, (150, 150, 160))
    text(c, x + 20, y + 25, 'NEXT UP', 20, (255, 255, 255), False)
    text(c, x + w - 16, y + 25, '2 WINS TO GO', 17, SUB, True, 'r')
    c.set_source_rgba(*c255((205, 127, 50))); c.set_line_width(4); c.new_sub_path(); c.arc(x + 52, y + 74, 26, 0, 2 * math.pi); c.stroke()
    text(c, x + 52, y + 82, '10', 20, (255, 255, 255), True, 'c')
    text(c, x + 96, y + 70, 'DOUBLE DIGITS', 24, (255, 255, 255), True)
    bar(c, x + 96, y + 84, 330, 6, 0.8, (205, 127, 50))
    text(c, x + 96, y + 104, '8 / 10 wins', 16, SUB)
    s.write_to_png(path)


tracks(sys.argv[1]); card(sys.argv[2])
