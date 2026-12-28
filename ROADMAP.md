# Trophy Cabinet roadmap

## Status

- 13 Dec 2026: design and plan agreed (`docs/superpowers/specs/2026-12-13-trophy-cabinet-design.md`, `docs/superpowers/plans/2026-12-13-trophy-cabinet.md`). Building v1.0.0.
- 14 Dec 2026: Brad found the first build underwhelming. Redesign before 1.0 (`docs/superpowers/specs/2026-12-14-trophy-cabinet-v1-redesign.md`, `docs/superpowers/plans/2026-12-14-trophy-cabinet-redesign.md`): the trophy card at the final result, an icon-grid cabinet, season trophies, 30 trophies in three tiers.
- 14 Dec 2026: the cabinet became an overlay drawn over a bare host screen (`docs/superpowers/specs/2026-12-14-cabinet-overlay-design.md`), with keyboard, mouse and pad input. **v1.0.0 released** on GitHub, the Swofty Addon Browser and OverTake (main = next at release).

## Launcher updates checked

- **13 Dec: up to 1.11.9** (upstream main). 1.11.0 added F1 25 Multiplayer (LAN rooms up to 24) and Co-op careers; nothing else touches live data, toasts, popups, storage or screens since the docs were read. swofty.core 0.2.15.

## Findings

- **Season of a Grand Prix (Time Traveller).** The `year` selector only matches in careers (`native/src/core/hooks/context.hpp`: `Op::year` reads `career->year`). There is no Grand Prix year. But every typed event carries a `swofty::events::Context` whose `content().id` is the active content package (the season box the game loaded, such as a classic season, through `apply/moments.cpp`). That's an addon-callable source with no raw offsets, so Time Traveller counts Grand Prix seasons too. The season key is `y<year>` in a career, else the content id, else `stock` (the game's own season).
- **Multiplayer witnesses.** `Context::room()` is set while this game is in a Swofty multiplayer room (role host/joiner), and `Context::mode()` names `split_screen` and `online_career`. Both are documented and stronger than flow-state names, so they're used as witnesses alongside the AI-driving flag and the flow-name list (spec), which is kept and checked in test 2.
- **Where the Context comes from.** `session.lap` (`swofty/systems/sessions.hpp`, fired from the game's ERS lap site, no UDP needed) passes a Context on every crossing; the first one in a session is captured. `session.start_lights` needs UDP output, so it isn't used.
- **Compiling here.** `pip install ziglang` gives zig 0.17.1 with libc++, so the real DLL (with `record.hpp`, which typed events need) builds in the cloud: about 2.5 minutes cold. `tests/syntax.sh` uses it.

## Next up

- Watch for player reports and logs (Swofty Manager bot, OverTake comments).
- Records earned with a DEV switch on are stamped `y` and ignored by release builds: run DEV_OFF.bat after testing.
- Optional: racing-wheel buttons in the cabinet (button numbers vary by wheel; needs a test log).
- Deferred minors from the redesign: see the SDD ledger notes below (HUD-editor sample card assumes its icon loaded; to_line writes r.version with 23 fields; no host test for correct_at_end glue; a queued card can show in a restarted race).

## Ideas for later

- **1.1 headline: "Your silverware"** (agreed 13 Dec): a second section or page on the cabinet screen listing real results from races.csv, such as wins and podiums per Grand Prix ("AUSTRALIAN GP: 2 WINS, 1 PODIUM") and career titles ("2020 DRIVERS' CHAMPION"). Same settings-page screen style, text rows only. Showing trophy pictures needs the badge grid, and first a check whether F1 25 ships 2D trophy images.

- 1.x: a badge grid screen with icons, modelled on Customisation → Badges.

## The screen (13 Dec)

- Built from Silly Season's generated ADDON SETTINGS page (31 rows) out of `D:\Swofty\cache\overlay\Default\077334178457ee45\swofty\ui\swofty_addon_48.ui`, cut to 25 rows (`tools/screen/`). Row labels and focus help are fixed text; values, the title and the about text are `#view_model_data.hud_tc_*` leaves.
- The launcher's checks: 0 screen problems, 0 hard findings, 2 warnings (`watchdog.stop` from `Action`, which every generated settings page has). The first build had `allowVMBinding` on and failed `check::screens` ("the page would stay blank and Back would not work"): it's off now, as on stock screens with no view model.
- Back goes to the screen's anchor, `settings_container` (the game's Settings), not the main menu: to check in test 1.
- The middle dot (U+00B7) in "UNLOCKED · 12 DEC 2026" and the em dash in the popup: check they render (test 1 and 2).

## Test 1 (13 Dec): the tile shows, the screen doesn't open

- The TROPHY CABINET tile appears on the main menu in the stock style. The screen registered and built (`root 'trophy_cabinet' built with result 0x0`).
- Pressing the tile fires `open_trophy_cabinet`, and nothing opens. The built `routes_frontend_general.uir` (extracted from the profile's `persistent.erp`) shows why: the build cloned a separate route group `open_trophy_cabinet`, but a home tile fires its route in `fe_home`'s group, and `fe_home` has no such route. Only ADDON SETTINGS gets one (`mod_menu`: close fe_home, Migrate options_flow, open swofty_settings). Swofty's documented ui.screen + ui.route + ui.tile recipe can't open a screen from the main menu on launcher 1.11.9.
- Launcher fix written (branch `fix-home-tile-routes` in the swoftylauncher clone; patch `0001-fix-ui-open-a-ui.route-screen-from-its-home-tile.patch`): `clone_route_groups` also adds an fe_home route named after the record, built like mod_menu, and gives the screen ADDON SETTINGS' Back (to the main menu). New test plus all 2757 swofty-core lib tests pass; cargo fmt clean.
- Plan: race testing goes on now. If the fix isn't merged when everything else is tested, 1.0 ships the collection as the game's popup from an ADDON SETTINGS row, and the screen comes in 1.1.
- Live state: on for Steam 26566308 (`[live] on`); `live::available()` reads false at load only because no session is up (tc2 says "waiting for a session").

## Test 2 (13 Dec, 1-lap Monaco, not won): race read as "not a race"

- The live session type read 0 at the first sample (0.1 s after session.start), and the tracker kept the first value. tc3 keeps the latest non-zero type (test `session_type_read_late`).
- Confirmed from the log: every AI car `ai_driving`, the player human; track name `monaco` (stock name matches Monaco Crown); track wetness 0.0 on the 0..1 scale; `total_laps` 1 from memory; the session context gives mode `grand_prix`, content '' (stock box), no room; no flow-state name matched the multiplayer list (most read as `#hash`).

## Next session: start here

1.2.0 (28 Dec 2026): TRACKS, NEXT UP, Hall of Fame counts kept trophies, Racing Bulls/Cadillac key fix. Brad chose to release it without an in-game test; it was checked with host tests, `sh tests/glue.sh` (whole races through the real addon source against a stand-in SDK) and a compile against the 1.13.65 SDK. **Not yet seen in game:** the TRACKS section and the NEXT UP card. If a player reports a problem, start there and ask for the Swofty log.

The game's own keys: Racing Bulls is `alphatauri`, Cadillac `gm_cadillac`, Austin `texas`, Interlagos `brazil`, Spa `spa_francorchamps`, Qatar `losail`.

v1.0.0 is out. Start from `next`, bump to a `-tc<N>` test label in kVersion for test builds, and set it back to the plain version for a release.

## Test 3 (13 Dec, career races) and the PR

- Career detected (dc-00070000, season 0, y2020); races counted; Maiden Win and From the Back unlocked; the popup showed "back in the menus" in the stock style. A simulated race counted (Clean Sheet, Charge): fixed in tc4 (`not_driven`). The career's standings only appeared after round 1, so no season-start snapshot: tc4 also saves the next season's start from the final table.
- Launcher fix PR: Swofty-Developments/SwoftyLauncher#2023 (open, opened 13 Dec). Release waits for it: then set compat.launcher to the launcher that ships it, test the screen once, and do Tasks 11–12 (drafts in docs/release/v1.0.0-drafts.md).

## Test 4 (14 Dec, launcher 1.12.0): the screen opens

- PR #2023 merged (in 1.11.14 and 1.12.0). The TROPHY CABINET tile opens the screen: stock layout, red title badge "TROPHY CABINET 25 / 25" (dev preview), 25 rows, help panel follows the focus, about panel "25 of 25 trophies unlocked. Latest: ...". Screenshot taken.
- The middle dot (U+00B7) drew as a box in the row values: tc5 writes "UNLOCKED - 13 DEC 2026". The em dash in the popup renders fine.
- compat.launcher raised to >=1.11.14. Next: Brad runs BUILD_RELEASE.bat, checks the dash and Back, DEV_OFF; then zip, notes, repo (ask first), push, upload steps.

## Redesign tests (14 Dec)

- **Grid spike (13:49):** the ADDON SETTINGS home grid copied as our screen works. A tile's icon (`textureOverride`) bound to a `#view_model_data` leaf switches live with `#overrides.home_screen.tiles_solo_6x6[name]`, `...6x6.name`, no `#`, and a stock `#overrides.settings.swofty_addons.<id>`; title, subtitle, details and screen title update live. Unfocused tiles dim every icon (stock). The icon sits lower right and overlaps long detail lines.
- **Home tile:** a `ui.tile` with an image is added but doesn't show in the text-style main menu: keep it without one.
- **Deploy:** the launcher copies an addon into the game folder and takes only files the registry references; `overlay::load_image` of a PNG nothing references fails ("is missing"). Every card icon is a `ui.texture_slice`.
- **Card test 1 (14:18, tc6):** the gate fired 2 s after the field classified, the race counted at the final result (y2026 from the stock 2026 box, 19 seasons installed), Lights to Flag unlocked and queued, the game's fonts loaded. Nothing drew: a HUD slot needs its `hud.slot` record in an `operations.hud` file (`hud/slots.json`), fixed in tc7.
