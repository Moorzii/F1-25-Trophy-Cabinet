# The Trophy Cabinet screen

`ui/trophy_cabinet.ui` is built, not hand-edited:

1. Copy a launcher-generated ADDON SETTINGS page with at least 25 rows from the Swofty build cache
   (`D:\Swofty\cache\overlay\<profile>\<hash>\swofty\ui\swofty_addon_<n>.ui`; v1.0.0 used Silly Season's 31-row page).
2. `python3 -I tools/screen/build_screen.py <that page> native/src/catalogue.hpp ui/trophy_cabinet.ui`
   (swoftylauncher's `tools/` folder on `SWOFTY_TOOLS`).
3. Check it:
   - `python3 -I <swoftylauncher>/tools/uicheck.py -s trophy_cabinet ui/trophy_cabinet.ui` (ids, hashes, signals)
   - `tc_screen.rs`: copy into `<swoftylauncher>/packages/core/examples/`, then
     `RUSTUP_TOOLCHAIN=stable cargo build --release -p swofty-core --example tc_screen` and run
     `target/release/examples/tc_screen ui/trophy_cabinet.ui <the page>`: the launcher's own addon-screen checks
     (`check::screens` + `check::ui_edit`, as a profile build runs them). Expected: 0 screen problems, 0 hard.
