"""Builds ui/trophy_cabinet.ui from a launcher-generated ADDON SETTINGS page.

The page the launcher generates for an addon with many options is the game's own settings screen: one row per
option, a help panel that shows the focused row's text, and the page's own scrolling. This script copies one,
keeps 25 rows, and turns it into the Trophy Cabinet:

- the root is renamed trophy_cabinet (the ui.screen record's key);
- each row's label is the trophy's name and its help is the trophy's description, as fixed text;
- each row's value is bound to #view_model_data.hud_tc_r<NN>_value, which the plugin writes;
- the screen title and the about panel are bound to #view_model_data.hud_tc_title and hud_tc_about;
- allowVMBinding is off (no screen view model; global paths only);
- Left/Right do nothing: their option commands, the arrows and the "adjust" hint are removed.

Usage: python3 -I tools/screen/build_screen.py <swofty_addon_N.ui with >= 25 rows> native/src/catalogue.hpp ui/trophy_cabinet.ui
The swoftylauncher tools folder must be on SWOFTY_TOOLS (default /home/claude/swofty/tools).
"""
import os
import re
import sys

sys.path.insert(0, os.environ.get('SWOFTY_TOOLS', '/home/claude/swofty/tools'))
from pkg import Pkg, Arr, Obj, Val  # noqa: E402
from uinode import (PROPS, EVENTS, children, child, name, is_node, rename_refs, fix_ids,  # noqa: E402
                    set_prop_value)

SCREEN = 'trophy_cabinet'
VM = '#view_model_data.hud_tc_'
ROWS = 25


def catalogue(path):
    text = open(path, encoding='utf-8').read()
    rows = re.findall(r'\{"([a-z_]+)", "([^"]+)", "([^"]+)",\s*Category::', text)
    assert len(rows) == ROWS, f'expected {ROWS} trophies in {path}, found {len(rows)}'
    return rows


def bind(label, path, default=''):
    t = label.items[PROPS].get('text')
    items = [(Val('stri', 'value'), Val('stri', default)), (Val('stri', 'dbentry'), Val('stri', path))]
    if t is None:
        label.items[PROPS].set('text', Obj(items))
    else:
        t.items = items


def set_text(label, text):
    t = label.items[PROPS].get('text')
    t.items = [(Val('stri', 'value'), Val('stri', text))]


def set_flag(node, key, value):
    o = node.items[PROPS].get(key)
    if o is None:
        set_prop_value(node, key, value, 'bool')
    else:
        o['value'].value = value


def events(node):
    ev = node.items[EVENTS]
    return ev.items if isinstance(ev, Arr) else []


def prune_signals(node, keep):
    """Drops signals keep() rejects, and events left with none, in node and every child."""
    ev = node.items[EVENTS]
    if isinstance(ev, Arr):
        out = []
        for e in ev.items:
            sigs = e.get('signals')
            if isinstance(sigs, Arr):
                sigs.items = [s for s in sigs.items if keep(e['eventName'].value, s)]
                if not sigs.items:
                    continue
            out.append(e)
        ev.items = out
    for c in children(node):
        if is_node(c):
            prune_signals(c, keep)


def main(src, cat, out):
    trophies = catalogue(cat)
    p = Pkg(open(src, 'rb').read())
    scr = p.root['Screens'].items[0]
    old = name(scr)
    rows = [c for c in children(scr) if is_node(c) and name(c).startswith('row_')]
    assert len(rows) >= ROWS, f'{src} has {len(rows)} rows; it needs at least {ROWS}'
    dropped = {f'{old}.{name(r)}' for r in rows[ROWS:]}
    scr.items[1].items = [c for c in children(scr) if not (is_node(c) and f'{old}.{name(c)}' in dropped)]
    rows = rows[:ROWS]

    def keep(event, sig):
        target = sig['to_object_name'].value
        if target in dropped:
            return False
        if event in ('navLeft', 'navRight'):
            return False  # option commands and their click sound: rows can't be changed
        return True

    prune_signals(scr, keep)
    # the page scrolls by hiding a row above as you move down; the last row has nowhere to go, as in the
    # generated page's own last row
    last = rows[ROWS - 1]
    last.items[EVENTS].items = [e for e in events(last) if e['eventName'].value != 'navDown']

    for k, (row, (tid, tname, tdesc)) in enumerate(zip(rows, trophies)):
        for e in events(row):
            if e['eventName'].value != 'focused':
                continue
            for s in e['signals'].items:
                target = s['to_object_name'].value
                attrs = s.get('attributes')
                if attrs is None or attrs.get('text') is None:
                    continue
                if target.endswith('description.set.title'):
                    attrs['text']['value'].value = tname
                elif target.endswith('description.set.body'):
                    attrs['text']['value'].value = tdesc
        toggle = child(row, 'toggle')
        set_text(child(toggle, 'label'), tname)
        bind(child(toggle, 'value'), f'{VM}r{k:02d}_value', 'LOCKED')
        for arrow in ('left_arrow', 'right_arrow'):
            set_flag(child(toggle, arrow), 'enabled', False)
            set_flag(child(toggle, arrow), 'visible', False)

    # the first row's help shows when the screen opens
    desc = child(child(scr, 'description'), 'set')
    set_text(child(desc, 'title'), trophies[0][1])
    set_text(child(desc, 'body'), trophies[0][2])

    bind(child(child(scr, 'screen_title'), 'title'), f'{VM}title', 'TROPHY CABINET')
    about = child(scr, 'about')
    set_text(child(about, 'title'), 'TROPHY CABINET')
    bind(child(about, 'body'), f'{VM}about', 'Your offline achievements.')

    adjust = child(child(scr, 'tooltips'), 'adjust')
    set_flag(adjust, 'enabled', False)
    set_flag(adjust, 'visible', False)

    # no screen view model: the core attaches one only to swofty_addon_ pages, and a screen that asks for one
    # without getting it stays blank (the launcher's check::screens rule). The global #view_model_data paths
    # above bind without it, as stock screens bind #persistent_flow theming with allowVMBinding off.
    set_flag(scr, 'allowVMBinding', False)

    rename_refs(scr, old, SCREEN)
    scr.items[PROPS]['name'].value = SCREEN
    fix_ids(scr)
    os.makedirs(os.path.dirname(out) or '.', exist_ok=True)
    open(out, 'wb').write(p.to_bytes())
    print(f'{out}: {ROWS} rows from {src} ({len(dropped)} dropped), root {old} -> {SCREEN}')


if __name__ == '__main__':
    main(*sys.argv[1:4])
