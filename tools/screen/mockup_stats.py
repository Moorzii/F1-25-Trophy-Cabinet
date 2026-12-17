"""Mockup of the 1.1 STATS section in the overlay cabinet. Not shipped code: a picture to agree the look."""
import sys
src = open(__file__.replace('mockup_stats.py', 'mockup.py')).read().rsplit('mock_wins(sys.argv[1])', 1)[0]
exec(src)

SECTIONS[:] = [('WINS', 6, 10), ('PERFECTION', 3, 5), ('PLACES', 2, 5), ('MILESTONES', 4, 10), ('RIVALS', 1, 4),
               ('CAREER', 1, 5), ('HALL OF FAME', 0, 1), ('SEASONS', 6, 19), ('STATS', 0, 0)]
_frame = frame


def frame_stats(c):
    # the 1.0 frame, then patch the header total to 40 and draw the STATS row's own summary
    _frame(c, 'STATS')
    rect(c, 1600, 80, 240, 60, (8, 10, 14), 0.0)


def stats_frame(c):
    backdrop(c)
    text(c, 96, 128, 'TROPHY CABINET', 46, (255, 255, 255), True)
    text(c, 96, 166, 'Your offline achievements, earned on track.', 20, SUB)
    text(c, 1824, 128, '19 / 40', 46, (255, 255, 255), True, 'r')
    text(c, 1824, 166, 'TROPHIES', 18, SUB, True, 'r')
    import math
    tx = 1560
    for tier, got, tot in (('gold', 3, 9), ('silver', 8, 18), ('bronze', 8, 13)):
        c.set_source_rgba(*c255(TIER[tier]))
        c.set_line_width(4)
        c.new_sub_path()
        c.arc(tx - 150, 120, 11, 0, 2 * math.pi)
        c.stroke()
        text(c, tx - 132, 128, f'{got}/{tot}', 22, (255, 255, 255), True)
        tx -= 110
    bar(c, 96, 190, 1728, 4, 19 / 40, RED)
    y = 236
    for nm, got, tot in SECTIONS:
        sel = nm == 'STATS'
        rect(c, 96, y, 340, 72, ROW if sel else HEAD, 0.96 if sel else 0.55)
        if sel:
            rect(c, 96, y, 5, 72, RED)
        text(c, 120, y + 32, nm, 21, (255, 255, 255), True, a=1 if sel else 0.75)
        if nm == 'STATS':
            text(c, 416, y + 32, '48 RACES', 17, (255, 255, 255) if sel else SUB, False, 'r')
            rect(c, 120, y + 50, 296, 4, RED if sel else (150, 150, 160), 1.0)
        else:
            text(c, 416, y + 32, f'{got} / {tot}', 19, SUB, False, 'r')
            bar(c, 120, y + 50, 296, 4, got / tot, (150, 150, 160))
        y += 76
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


def group_head(c, y, name):
    text(c, 470, y, name, 18, SUB, True)
    rect(c, 470, y + 10, 832, 2, (255, 255, 255), 0.12)


def mock(path, sel):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    c = cairo.Context(s)
    stats_frame(c)
    text(c, 470, 262, 'STATS', 26, (255, 255, 255), True)
    text(c, 1310, 262, 'FROM 48 RACES', 18, SUB, False, 'r')
    # TOTALS: 8 number tiles
    group_head(c, 300, 'TOTALS')
    totals = [('48', 'RACES'), ('17', 'WINS'), ('29', 'PODIUMS'), ('9', 'POLES'),
              ('212', 'LAPS LED'), ('14', 'FASTEST LAPS'), ('3', 'WET WINS'), ('3,412', 'KM DRIVEN')]
    idx = 0
    for i, (v, lab) in enumerate(totals):
        x = 470 + (i % 4) * 212
        y = 324 + (i // 4) * 108
        foc = idx == sel
        rect(c, x, y, 196, 96, ROW, 0.96)
        rect(c, x, y, 196, 3, RED if lab in ('WINS',) else (255, 255, 255), 0.9 if lab == 'WINS' else 0.35)
        text(c, x + 98, y + 54, v, 38, (255, 255, 255), True, 'c')
        text(c, x + 98, y + 80, lab, 15, SUB, True, 'c')
        if foc:
            c.set_source_rgba(1, 1, 1, 1)
            c.set_line_width(3)
            c.rectangle(x - 1.5, y - 1.5, 199, 99)
            c.stroke()
        idx += 1
    # FAVOURITES: 3 wide rows
    group_head(c, 568, 'FAVOURITES')
    favs = [('MOST RACED', 'SILVERSTONE', '9 RACES'), ('BEST TRACK', 'INTERLAGOS', '5 WINS'),
            ('BEST TEAM', 'FERRARI', '11 WINS')]
    for i, (lab, v, sub) in enumerate(favs):
        y = 592 + i * 60
        rect(c, 470, y, 832, 52, ROW, 0.96)
        text(c, 494, y + 33, lab, 17, SUB, True)
        text(c, 1100, y + 34, v, 24, (255, 255, 255), True, 'r')
        text(c, 1282, y + 33, sub, 17, SUB, False, 'r')
        if idx == sel:
            c.set_source_rgba(1, 1, 1, 1)
            c.set_line_width(3)
            c.rectangle(468.5, y - 1.5, 835, 55)
            c.stroke()
        idx += 1
    # STREAKS: 3 tiles
    group_head(c, 798, 'BEST STREAKS')
    streaks = [('4', 'WINS IN A ROW'), ('7', 'PODIUMS IN A ROW'), ('15', 'FINISHES IN A ROW')]
    for i, (v, lab) in enumerate(streaks):
        x = 470 + i * 282
        y = 822
        rect(c, x, y, 268, 70, ROW, 0.96)
        text(c, x + 24, y + 48, v, 34, (255, 255, 255), True)
        text(c, x + 84, y + 44, lab, 16, SUB, True)
        if idx == sel:
            c.set_source_rgba(1, 1, 1, 1)
            c.set_line_width(3)
            c.rectangle(x - 1.5, y - 1.5, 271, 73)
            c.stroke()
        idx += 1
    # details panel
    info = {
        1: ('17', 'WINS', 'Races you won, from 48 started.', [('35% WIN RATE', (255, 255, 255)), ('Latest: Interlagos, 14 Dec', SUB)]),
        9: ('INTERLAGOS', 'BEST TRACK', 'The circuit where you have won the most.', [('5 WINS FROM 7 RACES', (255, 255, 255)), ('Next best: Monza, 3 wins', SUB)]),
    }[sel]
    x, y, w = 1340, 236, 484
    rect(c, x, y, w, 40, HEAD, 0.97)
    rect(c, x, y, 5, 632, RED)
    text(c, x + 24, y + 27, 'SELECTED STAT', 18, (255, 255, 255))
    rect(c, x, y + 40, w, 592, ROW, 0.96)
    big = 96 if len(info[0]) <= 4 else 50
    text(c, x + w / 2, y + 250, info[0], big, (255, 255, 255), True, 'c')
    text(c, x + w / 2, y + 310, info[1], 22, RED, True, 'c')
    ly = y + 380
    for ln in wrap(c, info[2], 22, w - 80):
        text(c, x + w / 2, ly, ln, 22, (225, 228, 235), False, 'c')
        ly += 30
    ly += 30
    for ln, col in info[3]:
        text(c, x + w / 2, ly, ln, 20, col, False, 'c')
        ly += 30
    s.write_to_png(path)


mock(sys.argv[1], 1)
mock(sys.argv[2], 9)
