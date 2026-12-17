"""Writes registry/ui.json's ui.texture_slice block from the icons on disk (every PNG in ui/icons), so the
launcher deploys each one. Usage: python3 -I tools/icon/slices.py [registry/ui.json] [ui/icons]"""
import json
import os
import sys

path = sys.argv[1] if len(sys.argv) > 1 else 'registry/ui.json'
icons = sys.argv[2] if len(sys.argv) > 2 else 'ui/icons'
reg = json.load(open(path, encoding='utf-8'))
names = sorted(f[:-4] for f in os.listdir(icons) if f.endswith('.png'))
reg['ui.texture_slice'] = {n: {'array': 'overrides.home_screen.tiles_solo_6x6', 'name': n, 'image': f'ui/icons/{n}.png'}
                           for n in names}
with open(path, 'w', encoding='utf-8', newline='\n') as fh:
    json.dump(reg, fh, indent=2)
    fh.write('\n')
print(f'{len(names)} slices in {path}')
