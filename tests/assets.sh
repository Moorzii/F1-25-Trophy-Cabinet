#!/bin/sh
# Every trophy has lit and dim icons, plus the 3 season icons, each on disk and in registry/ui.json.
cd "$(dirname "$0")/.." || exit 1
python3 -I - <<'PY'
import json, os, re, sys
ids = re.findall(r'\{"([a-z_]+)", "[A-Z]', open('native/src/catalogue.hpp').read())
want = [f'tc_{i}_{s}' for i in ids for s in ('lit', 'dim')] + ['tc_season_dim', 'tc_season_lit', 'tc_season_gold']
reg = json.load(open('registry/ui.json'))['ui.texture_slice']
bad = [n for n in want if not os.path.exists(f'ui/icons/{n}.png') or n not in reg]
extra = [n for n in reg if n not in want]
print(f'{len(ids)} trophies, {len(want)} icons wanted, {len(reg)} slices; missing {bad}, extra {extra}')
sys.exit(1 if bad or extra or len(ids) != 40 else 0)
PY
