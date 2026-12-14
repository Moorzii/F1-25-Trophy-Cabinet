"""Builds ui/trophy_cabinet.ui: the bare host screen the cabinet overlay is drawn over.

The cabinet itself is drawn by the addon with swofty/overlay.hpp (native/src/cabinet_draw.hpp) while this screen is
open. The screen gives it the game's own Settings background and the stock Back: it is the launcher's ADDON SETTINGS
home (swofty_settings.ui in the Swofty build cache) with:

- the rows, labels and tiles removed, and every signal to them;
- the title hidden (the overlay draws its own header in its place);
- the Select tooltip hidden (nothing to press); Back, its tooltip, its key listener and the watchdog kept;
- the focus memory shared with ADDON SETTINGS (remember_*, restore_focus) dropped;
- allowVMBinding off (no view model).

Usage: python3 -I tools/screen/build_screen.py <swofty_settings.ui> ui/trophy_cabinet.ui
The swoftylauncher tools folder must be on SWOFTY_TOOLS (default /home/claude/swofty/tools).
(Before 14 Dec 2026 this built a tile grid; see git history.)
"""
import os
import sys

sys.path.insert(0, os.environ.get('SWOFTY_TOOLS', '/home/claude/swofty/tools'))
from pkg import Pkg, Arr, Obj, Val  # noqa: E402
from uinode import PROPS, EVENTS, CHILDREN, children, child, name, is_node, rename_refs, fix_ids  # noqa: E402

SCREEN = 'trophy_cabinet'


def set_flag(node, key, value):
    items = [(Val('stri', 'value'), Val('bool', value))]
    o = node.items[PROPS].get(key)
    if o is None:
        node.items[PROPS].set(key, Obj(items))
    else:
        o.items = items


def prune(node, keep):
    ev = node.items[EVENTS]
    if isinstance(ev, Arr):
        out = []
        for e in ev.items:
            sigs = e.get('signals')
            if isinstance(sigs, Arr):
                sigs.items = [s for s in sigs.items if keep(s['to_object_name'].value)]
                if not sigs.items:
                    continue
            out.append(e)
        ev.items = out
    for c in children(node):
        if is_node(c):
            prune(c, keep)


def main(src, out):
    p = Pkg(open(src, 'rb').read())
    scr = p.root['Screens'].items[0]
    old = name(scr)
    rename_refs(scr, old, SCREEN)
    scr.items[PROPS]['name'].value = SCREEN
    gone = ('col_0', 'restore_focus')
    scr.items[CHILDREN].items = [c for c in children(scr) if not (is_node(c) and (name(c) in gone or name(c).startswith('remember_')))]
    prune(scr, lambda target: not any(f'{SCREEN}.{g}' == target or target.startswith(f'{SCREEN}.{g}.') for g in gone)
          and 'remember_' not in target)
    for t in children(child(scr, 'tooltips')):
        if is_node(t) and name(t) == 'select':
            set_flag(t, 'enabled', False)
            set_flag(t, 'visible', False)
    set_flag(child(scr, 'screen_title'), 'visible', False)
    set_flag(scr, 'allowVMBinding', False)
    fix_ids(scr)
    os.makedirs(os.path.dirname(out) or '.', exist_ok=True)
    open(out, 'wb').write(p.to_bytes())
    print(f'{out}: bare host screen from {src}, root {old} -> {SCREEN}')


if __name__ == '__main__':
    main(*sys.argv[1:3])
