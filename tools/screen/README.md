# The Trophy Cabinet screen

`ui/trophy_cabinet.ui` is built, not hand-edited:

1. Copy the launcher-generated ADDON SETTINGS home screen from the Swofty build cache
   (`D:\Swofty\cache\overlay\<profile>\<hash>\swofty\ui\swofty_settings.ui`; v1.0.0 used the 14 Dec 2026 one).
   It is the game's stock Settings layout: labelled rows of icon tiles, details on the focused tile.
2. `python3 -I tools/screen/build_screen.py <that file> native/src/catalogue.hpp ui/trophy_cabinet.ui`
   (swoftylauncher's `tools/` folder on `SWOFTY_TOOLS`). 8 rows, 54 tiles (30 trophies, 24 season slots).
3. Check it:
   - `python3 -I <swoftylauncher>/tools/uicheck.py -s trophy_cabinet ui/trophy_cabinet.ui` (ids, hashes, signals)
   - `tc_screen.rs`: copy into `<swoftylauncher>/packages/core/examples/`, then
     `RUSTUP_TOOLCHAIN=stable cargo build --release -p swofty-core --example tc_screen` and run
     `target/release/examples/tc_screen ui/trophy_cabinet.ui <the copied file>`: the launcher's own addon-screen checks
     (`check::screens` + `check::ui_edit`, as a profile build runs them). Expected: 0 screen problems, 0 hard (the
     catalogue warnings are the same kinds the launcher's own ADDON SETTINGS home gets).
