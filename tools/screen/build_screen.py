"""Builds ui/trophy_cabinet.ui, the cabinet: an icon grid in the game's own Settings layout.

The launcher's ADDON SETTINGS home screen (swofty_settings.ui in the Swofty build cache) is the game's stock
Settings screen: labelled rows of tiles, each with an icon, a title and details that show on the focused tile, rows
that scroll sideways past three tiles and a block that scrolls down past two rows. This script copies one, keeps
its frame (title, tooltips, Back, watchdog) and one row, label and tile as prototypes, and builds the cabinet:

- one row per section: WINS, PERFECTION, PLACES, MILESTONES, RIVALS, CAREER, HALL OF FAME, SEASONS;
- one tile per trophy: its icon, title and status bound to #view_model_data.hud_tc_t<NN>_icon/_title/_value (the
  plugin writes them), its tier and description as fixed text in the details;
- SEASONS: 24 slots bound to hud_tc_s<NN>_icon/_title/_value, each shown or hidden by hud_tc_s<NN>_shown;
  the section label is bound to hud_tc_seasons_header;
- navigation built the way the launcher builds its own home (pages/home.rs): left/right along a row, up/down to
  the same column or the row's last tile, rows and columns scrolling by show/hide;
- Back and the watchdog kept; a tile press does nothing (no press event, no Select tooltip);
- the focus memory shared with ADDON SETTINGS (remember_*, restore_focus) dropped;
- allowVMBinding off (no screen view model; the global #view_model_data paths bind without one).

Usage: python3 -I tools/screen/build_screen.py <swofty_settings.ui> native/src/catalogue.hpp ui/trophy_cabinet.ui
The swoftylauncher tools folder must be on SWOFTY_TOOLS (default /home/claude/swofty/tools).
"""
import copy
import os
import re
import sys
import textwrap

sys.path.insert(0, os.environ.get('SWOFTY_TOOLS', '/home/claude/swofty/tools'))
from pkg import Pkg, Arr, Obj, Val  # noqa: E402
from uinode import PROPS, EVENTS, CHILDREN, children, child, name, is_node, rename_refs, fix_ids, signal  # noqa: E402

SCREEN = 'trophy_cabinet'
VM = '#view_model_data.hud_tc_'
ARRAY = '#overrides.home_screen.tiles_solo_6x6'
SEASON_SLOTS = 24
VISIBLE_COLUMNS = 3  # pages/mod.rs
HOME_ROWS = 2        # pages/mod.rs
DESC_WIDTH = 30
DESC_LINES = 3
SECTIONS = [('wins', 'WINS'), ('perfection', 'PERFECTION'), ('places', 'PLACES'), ('milestones', 'MILESTONES'),
            ('rivals', 'RIVALS'), ('career', 'CAREER'), ('meta', 'HALL OF FAME'), ('seasons', 'SEASONS')]
# SEASONS is the last row: its spare slots are hidden, and navigation is fixed at build time, so the only way onto
# the row is from HALL OF FAME's single tile, which lands on column 0 (the newest season, always there).
TIER = {'bronze': 'BRONZE TROPHY', 'silver': 'SILVER TROPHY', 'gold': 'GOLD TROPHY'}
SEASON_DESC = "Win a race in this season to light it. Win its drivers' title for gold."


def catalogue(path):
    text = open(path, encoding='utf-8').read()
    rows = re.findall(r'\{"([a-z_]+)",\s*"([^"]+)",\s*"([^"]+)",\s*Category::(\w+),\s*(\d+),\s*Tier::(\w+)\}', text)
    assert len(rows) == 30, f'expected 30 trophies in {path}, found {len(rows)}'
    return [dict(id=r[0], name=r[1], desc=r[2], cat=r[3], target=int(r[4]), tier=r[5]) for r in rows]


def wrap(text):
    lines = textwrap.wrap(text, DESC_WIDTH)
    if len(lines) > DESC_LINES:
        lines = lines[:DESC_LINES]
        lines[-1] = lines[-1][:DESC_WIDTH - 3].rstrip() + '...'
    return '\n'.join(lines)


def bind(node, key, path, default='', kind='stri'):
    items = [(Val('stri', 'value'), Val(kind, default)), (Val('stri', 'dbentry'), Val('stri', path))]
    o = node.items[PROPS].get(key)
    if o is None:
        node.items[PROPS].set(key, Obj(items))
    else:
        o.items = items


def set_text(node, text):
    o = node.items[PROPS].get('text')
    items = [(Val('stri', 'value'), Val('stri', text))]
    if o is None:
        node.items[PROPS].set('text', Obj(items))
    else:
        o.items = items


def set_flag(node, key, value):
    o = node.items[PROPS].get(key)
    if o is None:
        node.items[PROPS].set(key, Obj([(Val('stri', 'value'), Val('bool', value))]))
    else:
        o.items = [(Val('stri', 'value'), Val('bool', value))]


def events(node):
    ev = node.items[EVENTS]
    return ev.items if isinstance(ev, Arr) else []


def event(event_name, sigs):
    return Obj([(Val('stri', 'eventName'), Val('stri', event_name)), (Val('stri', 'signals'), Arr(sigs)),
                (Val('stri', 'event'), Val('ui32', 0))])


def prune(node, keep):
    """Drops signals keep(event, target) rejects, and events left with none, in node and every child."""
    ev = node.items[EVENTS]
    if isinstance(ev, Arr):
        out = []
        for e in ev.items:
            sigs = e.get('signals')
            if isinstance(sigs, Arr):
                sigs.items = [s for s in sigs.items if keep(e['eventName'].value, s['to_object_name'].value)]
                if not sigs.items:
                    continue
            out.append(e)
        ev.items = out
    for c in children(node):
        if is_node(c):
            prune(c, keep)


def scroll_to(items, to, visible, from_pin):
    """pages/home.rs scroll_to: a row scrolled to show column `to`."""
    hidden = max(0, to + 1 - visible)
    return [signal(p, 'hide' if i < hidden else 'show', from_pin) for i, p in enumerate(items[:max(0, len(items) - visible)])]


def main(src, cat, out):
    trophies = catalogue(cat)
    p = Pkg(open(src, 'rb').read())
    scr = p.root['Screens'].items[0]
    old = name(scr)
    rename_refs(scr, old, SCREEN)
    scr.items[PROPS]['name'].value = SCREEN
    col = child(scr, 'col_0')
    col_path = f'{SCREEN}.col_0'
    label_proto = child(col, 'label_0')
    row_proto = child(col, 'row_0')
    tile_proto = children(row_proto)[0]
    tile_proto_path = f'{col_path}.row_0.{name(tile_proto)}'

    # the screen frame: no focus memory, no press, no Select tooltip
    scr.items[CHILDREN].items = [c for c in children(scr)
                                 if not (is_node(c) and (name(c).startswith('remember_') or name(c) == 'restore_focus'))]
    prune(scr, lambda ev, target: 'remember_' not in target and 'restore_focus' not in target)
    tips = child(scr, 'tooltips')
    for t in children(tips):
        if is_node(t) and name(t) == 'select':
            set_flag(t, 'enabled', False)
            set_flag(t, 'visible', False)

    # rows: (key, label, [tile specs])
    by_cat = {}
    for k, t in enumerate(trophies):
        by_cat.setdefault(t['cat'], []).append((k, t))
    rows = []
    for key, label in SECTIONS:
        if key == 'seasons':
            rows.append((key, label, [('season', j, None) for j in range(SEASON_SLOTS)]))
        else:
            rows.append((key, label, [('trophy', k, t) for k, t in by_cat[key]]))
    assert sum(len(r[2]) for r in rows) == 30 + SEASON_SLOTS

    new_kids, row_paths, label_paths, tiles = [], [], [], []
    n = 0
    for r, (key, label, specs) in enumerate(rows):
        lname, rname = f'label_{r}', f'row_{r}'
        lab = copy.deepcopy(label_proto)
        rename_refs(lab, f'{col_path}.label_0', f'{col_path}.{lname}')
        lab.items[PROPS]['name'].value = lname
        if key == 'seasons':
            bind(child(lab, 'title'), 'text', f'{VM}seasons_header', label)
        else:
            set_text(child(lab, 'title'), label)
        row = copy.deepcopy(row_proto)
        rename_refs(row, f'{col_path}.row_0', f'{col_path}.{rname}')
        row.items[PROPS]['name'].value = rname
        row.items[CHILDREN].items = []
        paths = []
        for kind, k, t in specs:
            tname = f't{n}'
            n += 1
            path = f'{col_path}.{rname}.{tname}'
            tile = copy.deepcopy(tile_proto)
            rename_refs(tile, tile_proto_path, path)
            tile.items[PROPS]['name'].value = tname
            # keep focused/unfocused (details show, watchdog stop); drop nav and press, rebuilt below
            tile.items[EVENTS].items = [e for e in events(tile) if e['eventName'].value in ('focused', 'unfocused')]
            info = child(tile, 'info')
            if kind == 'trophy':
                leaf = f'{VM}t{k:02d}'
                bind(child(tile, 'icon'), 'textureOverride', f'{leaf}_icon', f'{ARRAY}[tc_{t["id"]}_dim]')
                bind(child(tile, 'title'), 'text', f'{leaf}_title', t['name'])
                bind(child(tile, 'subtitle'), 'text', f'{leaf}_value', 'LOCKED')
                set_text(child(info, 'by'), TIER[t['tier']] + '\n')
                set_text(child(info, 'desc'), wrap(t['desc']))
            else:
                leaf = f'{VM}s{k:02d}'
                bind(child(tile, 'icon'), 'textureOverride', f'{leaf}_icon', f'{ARRAY}[tc_season_dim]')
                bind(child(tile, 'title'), 'text', f'{leaf}_title', '')
                bind(child(tile, 'subtitle'), 'text', f'{leaf}_value', '')
                bind(tile, 'visible', f'{leaf}_shown', False, 'bool')
                set_text(child(info, 'by'), 'SEASON\n')
                set_text(child(info, 'desc'), wrap(SEASON_DESC))
            row.items[CHILDREN].items.append(tile)
            paths.append(path)
        new_kids += [lab, row]
        row_paths.append(f'{col_path}.{rname}')
        label_paths.append(f'{col_path}.{lname}')
        tiles.append(paths)
    col.items[CHILDREN].items = new_kids

    # navigation, as pages/home.rs builds the launcher's own home
    by_path = {}
    for r_node in new_kids:
        if name(r_node).startswith('row_'):
            for t in children(r_node):
                by_path[f'{col_path}.{name(r_node)}.{name(t)}'] = t
    for r, row_tiles in enumerate(tiles):
        for c, path in enumerate(row_tiles):
            evs = []
            if c > 0:
                sigs = [signal(row_tiles[c - 1], 'focus', 'navLeft')]
                if len(row_tiles) > VISIBLE_COLUMNS:
                    sigs.append(signal(row_tiles[c - 1], 'show', 'navLeft'))
                evs.append(event('navLeft', sigs))
            if c + 1 < len(row_tiles):
                sigs = [signal(row_tiles[c + 1], 'focus', 'navRight')]
                if len(row_tiles) > VISIBLE_COLUMNS and c + 1 >= VISIBLE_COLUMNS:
                    sigs.append(signal(row_tiles[c + 1 - VISIBLE_COLUMNS], 'hide', 'navRight'))
                evs.append(event('navRight', sigs))
            if r > 0:
                above = tiles[r - 1]
                to = min(c, len(above) - 1)
                sigs = scroll_to(above, to, VISIBLE_COLUMNS, 'navUp')
                if len(tiles) > HOME_ROWS:
                    sigs += [signal(label_paths[r - 1], 'show', 'navUp'), signal(row_paths[r - 1], 'show', 'navUp')]
                sigs.append(signal(above[to], 'focus', 'navUp'))
                evs.append(event('navUp', sigs))
            if r + 1 < len(tiles):
                below = tiles[r + 1]
                to = min(c, len(below) - 1)
                sigs = scroll_to(below, to, VISIBLE_COLUMNS, 'navDown')
                if len(tiles) > HOME_ROWS and r + 1 >= HOME_ROWS:
                    sigs += [signal(label_paths[r + 1 - HOME_ROWS], 'hide', 'navDown'),
                             signal(row_paths[r + 1 - HOME_ROWS], 'hide', 'navDown')]
                sigs.append(signal(below[to], 'focus', 'navDown'))
                evs.append(event('navDown', sigs))
            by_path[path].items[EVENTS].items.extend(evs)

    bind(child(child(scr, 'screen_title'), 'title'), 'text', f'{VM}title', 'TROPHY CABINET')
    set_flag(scr, 'allowVMBinding', False)
    fix_ids(scr)
    os.makedirs(os.path.dirname(out) or '.', exist_ok=True)
    open(out, 'wb').write(p.to_bytes())
    print(f'{out}: {len(tiles)} rows, {n} tiles ({SEASON_SLOTS} season slots) from {src}, root {old} -> {SCREEN}')


if __name__ == '__main__':
    main(*sys.argv[1:4])
