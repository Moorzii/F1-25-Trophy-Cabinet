# Trophy Cabinet Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build and release Trophy Cabinet 1.0.0, an offline achievements addon for F1 25 (Swofty Launcher) with 25 trophies, native toast and popup announcements, and a TROPHY CABINET home tile that opens a stock-looking list screen.

**Architecture:** Pure, host-tested C++ headers do all the deciding: the catalogue, record I/O, per-race tracking, trophy derivation, career titles and text. One glue file (`trophy_cabinet.cpp`) turns Swofty std-library reads (live, career, standings, storage, events) into plain structs, calls the logic, and writes results to storage, the HUD toast, the game popup and the screen's view-model leaves. The screen is a copy of a launcher ADDON SETTINGS page bound to `view_model_data.hud_tc_*` leaves, registered through `ui.screen`, `ui.route` and `ui.tile` records.

**Tech Stack:** C++23. Built with zig (`c++ -target x86_64-windows-gnu -std=c++23`) on Brad's PC, and clang `-std=c++2b` for host tests and syntax checks in the cloud. Swofty SDK headers from `swoftylauncher/packages/sdk/include`. Python tools from `swoftylauncher/tools` (`pkg.py`, `uitree.py`, `uinode.py`, `uicheck.py`, `erp.py`) for the screen.

**Spec:** `docs/superpowers/specs/2026-12-13-trophy-cabinet-design.md`

## Global Constraints

- Addon id `moorzii.trophy-cabinet`, name `Trophy Cabinet`, version `1.0.0`, author `Moorzii`, MIT, repository `https://github.com/Moorzii/F1-25-Trophy-Cabinet`.
- Game access only through the Swofty std library and launcher bindings (`api->resolve`, guarded). No pattern scanning, hard-coded addresses, overlay, hud.slot or D3D. Check memory before reading it (the std library does this; the addon reads no memory itself).
- Every log line starts `[trophy-cabinet v<version>]`; test builds add `-<tag>` (`v1.0.0-tc1`).
- Read-only: never write game saves, settings or the game's hardware settings file.
- No pack-specific code, names or text. Tracks, teams and seasons come from what the game reports.
- Toast: main line `TROPHY UNLOCKED`, detail = trophy name, 5 s, default icon; each string ≤ 200 bytes.
- Popup: title `TROPHY UNLOCKED` (one) or `<n> TROPHIES UNLOCKED`; body ≤ 4000 bytes; one line per trophy `NAME — description`.
- Settings ids: `notifications` (toggle, true), `min_length` (choice `quarter` "25% or longer" default / `any` "Any length"), `detailed_log` (toggle, false).
- 25% rule: `total_laps × track_length_m ≥ 60000`.
- Dev switch files in addon storage: `dev_preview.txt`, `dev_any_length.txt`.
- Storage files: `races.csv`, `laps_led.csv`, `trophies.csv`, `careers/<key>.txt`.
- `compat.launcher` ≥ the launcher Brad runs at test time, never below `1.10.109`. `experimental_features: ["telemetry"]`.
- PC dev folder `C:\F1ModDev\TrophyCabinet`; Swofty data `D:\Swofty` with fallback `%LOCALAPPDATA%\Swofty`; game under `D:\SteamLibrary\steamapps\common\F1 25`.
- Commit with author Moorzii; never force-push; push only as described in Task 12.

## Review Focus

1. **The classification is re-sorting** (every `position` reads 0 for a frame). A lap sample of P0 must count neither as leading nor as "P10 or lower". Test in Task 3.
2. **Position changes after you cross the line** (the game simulates the rest and applies penalties). The settled result is the last reading before `session.end`, not the one at the line. Test in Task 3.
3. **The player's car changes mid-race** (`session.generation` bump with a different player vehicle, such as a spectator switch or a car swap). The race doesn't count (`player changed`). Test in Task 3.
4. **A half-written last line in a CSV** (the game crashed mid-append), plus blank lines and Windows line endings. The bad line is skipped and counted, and the rest loads. Test in Task 2.
5. **The first launch after an update derives several unlocks from history.** They're added silently with no popup; a normal race that unlocks many at once stays under 4000 bytes. Test in Task 4 and Task 5.

---

## File structure

```
swofty.json                      manifest: options, operations.native, experimental features
registry/ui.json                 ui.screen trophy_cabinet, ui.route open_trophy_cabinet, ui.tile trophy_cabinet_tile
ui/trophy_cabinet.ui             the screen (copied ADDON SETTINGS page, rebound)
native/src/trophy_cabinet.cpp    Swofty glue only
native/src/catalogue.hpp         the 25 trophies: ids, names, categories, descriptions, targets
native/src/records.hpp           RaceRecord / LapLed / Unlock structs and CSV round trip
native/src/race_tracker.hpp      per-session state machine → RaceRecord or a not-counted reason
native/src/trophies.hpp          derive progress for every trophy from records
native/src/career_logic.hpp      season-start snapshot, title checks, career file lines
native/src/present.hpp           toast, popup, screen and tile text
tests/logic_test.cpp (+ *.inc)   host tests; tests/run.sh; tests/syntax.sh; tests/stub/windows.h
tools/screen/                    scripts that build and check ui/trophy_cabinet.ui
icon.png, README.md, ROADMAP.md, LICENSE, .gitignore
BUILD_TEST.bat, BUILD_RELEASE.bat   (PC only, gitignored as in Teammate Tracker)
```

---

### Task 1: Scaffold, research spike and test harness

**Files:**
- Create: `swofty.json`, `.gitignore` (copy Teammate Tracker's), `LICENSE` (MIT, Moorzii), `README.md` (stub with changelog heading), `ROADMAP.md`, `tests/run.sh`, `tests/syntax.sh`, `tests/stub/windows.h` (copy from Teammate Tracker, renaming `TT_` defines to `TC_`), `tests/logic_test.cpp`, `native/src/trophy_cabinet.cpp` (loads and logs `loaded!` only).
- Vendor: `native/include/` ← `swoftylauncher/packages/sdk/include` at upstream/main (gitignored).

**Interfaces:**
- Produces: `tests/run.sh` compiles `tests/logic_test.cpp` with `-std=c++2b -Wall -Wextra -Werror -Inative/src -Inative/include` and runs it. `logic_test.cpp` has a minimal `CHECK(cond)` macro and `#include`s one `*_tests.inc` per logic header. `tests/syntax.sh` checks `trophy_cabinet.cpp` with `-DTC_TEST_BUILD` and `-DTC_RELEASE_BUILD`.

- [ ] **Step 1:** Write the files above. `swofty.json` follows Teammate Tracker's shape: the three options from Global Constraints with the descriptions below, `operations.native: [{ "dll": "native/trophy_cabinet.dll", "early": false }]`, `requires swofty.core` at the core version upstream/main ships (read it from the launcher repo), and `compat.launcher ">=1.10.109"` for now.
  - `notifications`: "Announce new trophies: a race notification on track, and a popup on the results screen."
  - `min_length`: "Which races count. 25% or longer stops 1-lap races handing out trophies."
  - `detailed_log`: "Log every trophy's verdict after each race, for bug reports."
- [ ] **Step 2: Research spike.** In `swoftylauncher`, look for (a) a documented or exported way to read the loaded Grand Prix season or entrant list year (`docs/std/content.md`, `docs/reference/std`, `re/bindings`, `packages/sdk/include/swofty/systems/content.hpp`); (b) the flow-state names of the LAN lobby and online menus (`re/`, `packages/core/src/games/f1_25`). Write the findings to ROADMAP.md under "Findings". Decision rule: if (a) gives an addon-callable source without raw offsets, Time Traveller counts Grand Prix seasons too; otherwise it's career seasons only, and Task 2's catalogue uses the description "Win in five different career seasons." If (b) finds names, add them to the word list in Task 3 alongside `Lobby, Online, Multiplayer, Network, Lan`.
- [ ] **Step 3:** Run `tests/run.sh` and `tests/syntax.sh`. Expected: `0 failures` and `syntax ok (test and release builds)`.
- [ ] **Step 4:** Commit `scaffold, research findings`.

### Task 2: Catalogue and records

**Files:**
- Create: `native/src/catalogue.hpp`, `native/src/records.hpp`, `tests/records_tests.inc`.

**Interfaces:**
- Produces (namespace `tc`):
  - `enum class Category { wins, perfection, places, milestones, rivals, career, meta };`
  - `struct Trophy { std::string_view id, name, description; Category category; int target; };` (`target` is 0 for yes/no trophies, otherwise the counter goal).
  - `inline constexpr std::array<Trophy, 25> kTrophies` in the spec's order, with names upper case and ids as in the spec. Descriptions are the spec's one-line conditions in sentence case, for example `"Win from P15 or lower on the grid."`.
  - `const Trophy *find_trophy(std::string_view id);`
  - `enum class Mode : char { gp = 'g', driver = 'd', my_team = 'm' };`
  - `enum class Finish : uint8_t { finished = 3, dnf = 4, dsq = 5, nc = 6, retired = 7 };`
  - `struct RaceRecord { int version = 1; bool dev; std::string date /*YYYY-MM-DD*/; Mode mode; std::string career_key; int season_index /*-1 none*/; int season_year /*0 none*/; std::string track, team; int grid, finish_pos; Finish status; int laps, laps_led; bool fastest_lap; bool wet, clean; char beat_teammate /*'y','n','-'*/; int lowest_pos; float length_km; };`
  - `struct LapLed { bool dev; std::string date; std::string session_id; int lap; };`
  - `struct Unlock { std::string id, date, source /*"race:<date>:<track>" or "career" or "history"*/; bool dev; };`
  - `std::string to_line(const RaceRecord&)`, `std::optional<RaceRecord> race_from_line(std::string_view)`, and the same pair for `LapLed` and `Unlock`.
  - `template <class T> struct Loaded { std::vector<T> rows; size_t skipped; };` with `Loaded<RaceRecord> load_races(std::string_view text)` (and `load_laps`, `load_unlocks`).
  - The CSV format is comma-separated with no quoting. Fields that could hold commas (track, team, career key) are sanitised on write: `,` `\r` `\n` become `_`.

- [ ] **Step 1: Write failing tests** in `records_tests.inc`:
  - `catalogue_has_25_unique_ids`: 25 entries, ids unique, every name non-empty and ≤ 40 bytes, every description ≤ 120 bytes; `find_trophy("grand_slam")->target == 0`; `find_trophy("centurion")->target == 100`; `find_trophy("leader_of_the_pack")->target == 100`; `find_trophy("double_digits")->target == 10`; `find_trophy("grand_tour")->target == 24`; `find_trophy("globetrotter")->target == 10`; `find_trophy("journeyman")->target == 5`; `find_trophy("time_traveller")->target == 5`; `find_trophy("purple_patch")->target == 10`; `find_trophy("teammate_destroyer")->target == 10`; `find_trophy("podium_collector")->target == 25`.
  - `race_line_round_trip`: a fully populated record survives `to_line` then `race_from_line` field for field, and a track `"a,b"` reads back as `"a_b"`.
  - `bad_lines_skipped` (Review Focus 4): the text `<good>\r\n\n<good>\n<good truncated mid-field>` loads 2 rows, `skipped == 1`; an unknown future `version` (2) is skipped too.
  - `lap_and_unlock_round_trip`.
- [ ] **Step 2:** Run `tests/run.sh`. Expected: compile failure (headers missing).
- [ ] **Step 3:** Implement both headers.
- [ ] **Step 4:** Run `tests/run.sh`. Expected: all pass.
- [ ] **Step 5:** Commit `catalogue and race records`.

### Task 3: Race tracker

**Files:**
- Create: `native/src/race_tracker.hpp`, `tests/tracker_tests.inc`.

**Interfaces:**
- Consumes: `RaceRecord`, `LapLed`, `Mode`, `Finish` (Task 2).
- Produces (namespace `tc`):
  - `struct CarSnap { uint32_t vehicle; bool racer, player, ai_driving; int position /*0 unknown*/; int lap /*game counter, 0 on lap 1*/; uint8_t result_status; std::optional<int> grid; std::optional<uint8_t> warnings, track_limit_warnings, drive_through, stop_go; std::optional<float> time_penalty_s; char tyre /*0 unknown*/; std::string team_key; };`
  - `struct SessionSnap { uint32_t type; uint8_t game_mode; int player /*-1 none*/; uint32_t generation; std::optional<uint32_t> total_laps; float track_length_m; std::string track; std::optional<uint32_t> fastest_lap_vehicle; std::optional<float> wetness; bool hud_visible; std::vector<CarSnap> cars; };`
  - `struct Context { Mode mode; std::string career_key; int season_index, season_year; uint32_t humans; bool multiplayer_route; bool any_length; bool dev; std::string date, session_id; std::optional<uint32_t> teammate_vehicle; };`
  - `enum class NotCounted { not_race, time_trial, no_player, coop, other_human, multiplayer_route, too_short, unknown_length, player_changed, restarted, quit, no_finish_data };` and `const char *name(NotCounted)`.
  - `class RaceTracker { public: void begin(const Context&); std::optional<LapLed> frame(const SessionSnap&); void restart(); std::variant<RaceRecord, NotCounted> settle(); const std::vector<std::string>& detail() const; };`
    - `frame` samples the player at each new lap counter value, and returns a `LapLed` when that completed lap ended in P1 and the race passes every check knowable so far.
    - `settle` is called on `session.end` with `a == 0` or `a == 2`; `restart()` is called on `a == 1`.
    - `detail()` holds the detailed-log lines.
  - `bool is_wet_tyre(char t)` is true for `'I'` and `'W'`.
  - `inline constexpr float kMinMetres = 60000.f;` `inline constexpr float kWetFraction = 0.5f;` `inline constexpr float kWetness = 0.5f;`
  - `bool multiplayer_state_name(std::string_view)`: case-insensitive match on the word list from Task 1.

Rules, applied exactly as the spec's "When a race counts" and "Edge cases" sections describe:
- Lap samples are keyed by completed lap number, so a re-driven lap (flashback) overwrites its sample. Samples are taken only while `hud_visible`.
- A sample with `position == 0` is discarded (Review Focus 1).
- "Lead every lap" means a sample exists for every completed lap `1..laps` and each says P1.
- `lowest_pos` is the worst P across samples.
- The result (`finish_pos`, `status`, `fastest_lap`, penalties) is the last reading before `settle` (Review Focus 2).
- `clean` requires every penalty field present and zero, and `length ≥ kMinMetres` even when `any_length`.
- `wet`: inters or wets on at least `kWetFraction` of samples, or wetness ≥ `kWetness` on at least `kWetFraction` of samples.
- `beat_teammate`: `'-'` when there's no teammate; `'y'` when you finished and they didn't, or both finished and your position is better; else `'n'`.
- `other_human`: any racer other than the player with `ai_driving == false` in any frame.
- `player_changed`: the player's vehicle id differs from the first frame's.

- [ ] **Step 1: Write failing tests** in `tracker_tests.inc`, each driving `begin`, then frames, then `settle`:
  - `counts_a_plain_win`: a 5-lap race (total_laps 20 at 5000 m), P1 throughout, finished. Expect a record with `finish_pos 1`, `laps_led 5`, and five `LapLed`s returned.
  - `grid_and_fastest_lap_recorded`
  - `quit_is_not_a_race`: no final status → `quit`.
  - `restart_throws_attempt_away`: after `restart()`, `settle` reports `restarted` until `begin` is called again.
  - `flashback_overwrites_lap`: lap 3 sampled P2, then lap 3 re-driven P1 → `laps_led` counts it once and "lead every lap" holds.
  - `p0_sample_ignored` (Review Focus 1): a P0 frame at a lap end doesn't change `laps_led` or `lowest_pos`.
  - `late_position_change_settles` (Review Focus 2): finished P1, then the reading drops to P2 before `settle` → `finish_pos 2`.
  - `player_change_not_counted` (Review Focus 3).
  - `exclusions`: Time Trial (`game_mode 2`), `player -1`, `humans 2`, one racer with `ai_driving false`, and `multiplayer_route true` each give their `NotCounted`.
  - `length_rule`: 19 laps × 3337 m (63.4 km) counts; 17 laps × 3337 m (56.7 km) gives `too_short`; `any_length` counts it; a missing `total_laps` gives `unknown_length` unless `any_length`.
  - `clean_rules`: one track-limit warning → `clean false`; a missing penalty field → `clean false`; a 1-lap race under `any_length` → `clean false`.
  - `wet_rules`: inters on 3 of 5 samples → wet; inters on 2 of 5 with wetness 0.7 on 3 of 5 → wet; neither → dry.
  - `teammate_rules`: you P3 vs teammate DNF → `'y'`; both finished, you P5 vs P4 → `'n'`; no teammate → `'-'`.
  - `multiplayer_names`: `"StateLanLobby"`, `"StateOnlineMenu"` match; `"StateTeamHQUpdate"`, `"StateSession"` don't.
- [ ] **Step 2:** Run `tests/run.sh`. Expected: these tests fail.
- [ ] **Step 3:** Implement `race_tracker.hpp`.
- [ ] **Step 4:** Run `tests/run.sh`. Expected: all pass.
- [ ] **Step 5:** Commit `race tracker`.

### Task 4: Trophy derivation

**Files:**
- Create: `native/src/trophies.hpp`, `tests/trophies_tests.inc`.

**Interfaces:**
- Consumes: Task 2 records and catalogue; `CareerFacts` (Task 5; declare it in `trophies.hpp` so Task 5 fills it).
- Produces:
  - `struct CareerFacts { std::vector<std::string> titles /*"world_champion", "giant_killer", "constructors_champion"*/; };`
  - `struct Progress { std::string_view id; bool unlocked; int count, target; std::string verdict /*"no (grid P3, needs P15 or lower)"*/; };`
  - `std::array<Progress, 25> derive(std::span<const RaceRecord>, std::span<const LapLed>, const CareerFacts&, bool include_dev = false);` Dev rows are ignored unless `include_dev` is set. The glue sets it only while a dev switch is on, to find what to announce.
  - `std::vector<std::string_view> newly_unlocked(const std::array<Progress,25>& now, std::span<const Unlock> known, bool dev = false);` returns ids unlocked now that aren't in `known`. With `dev` false only non-dev unlocks count as known; with `dev` true both do. Dev announcements are written with `dev = true`.

The rules are exactly the spec's list. Points that need pinning:
- "Win" means `finish_pos == 1 && status == finished`.
- Streaks (Hat-trick, Iron Man) run over races in file order.
- From the Back needs `grid >= 15`.
- Phoenix needs a win with `lowest_pos >= 10`.
- Charge needs `status == finished && grid - finish_pos >= 10`.
- Grand Slam needs `grid == 1 && win && fastest_lap && laps_led == laps`.
- Globetrotter and Grand Tour count distinct `track` values among wins; Journeyman counts distinct `team`; Time Traveller counts distinct non-zero `season_year`.
- Leader of the Pack counts distinct `(session_id, lap)` pairs.
- Hall of Fame needs the other 24.

- [ ] **Step 1: Write failing tests:** one pass case and one near-miss case per trophy (for example `from_the_back_p15_yes` / `from_the_back_p14_no`), plus:
  - `streak_broken_by_dnf`
  - `dev_rows_ignored` (default) and `dev_rows_counted_when_asked` (`include_dev = true`)
  - `leader_counts_distinct_laps`
  - `hall_of_fame_needs_all_24`
  - `newly_unlocked_diffs_known`
  - `history_unlocks_silent` (Review Focus 5): ids derived from history on load are returned by `newly_unlocked`, and the glue marks them `source "history"` without announcing. Assert here that `newly_unlocked` returns them; Task 8's glue test is a log check.
- [ ] **Step 2:** Run. Expected: fail.
- [ ] **Step 3:** Implement.
- [ ] **Step 4:** Run. Expected: pass.
- [ ] **Step 5:** Commit `trophy derivation`.

### Task 5: Career titles and presentation text

**Files:**
- Create: `native/src/career_logic.hpp`, `native/src/present.hpp`, `tests/career_tests.inc`, `tests/present_tests.inc`.

**Interfaces:**
- Consumes: Tasks 2 and 4.
- Produces:
  - `struct SeasonStart { int season_index; std::vector<uint32_t> team_order; };`
  - `struct TitleCheck { bool complete; bool player_p1_drivers, player_p1_constructors; uint32_t player_team; int rounds; int season_index; bool my_team; };`
  - `std::vector<std::string> titles_earned(const TitleCheck&, const std::optional<SeasonStart>&, int counted_rounds, std::string *why);` applies the half-rounds rule (`counted_rounds * 2 >= rounds`) and bottom three (`index >= size - 3`).
  - `int counted_rounds(std::span<const RaceRecord>, std::string_view career_key, int season_index);` counts distinct `date + track` pairs (one per weekend round).
  - `std::string season_start_line(const SeasonStart&)` / `std::optional<SeasonStart> season_start_from_line(std::string_view)`; titles counted are stored as `title,<season_index>,<id>` lines.
  - `present.hpp`:
    - `std::string row_value(const Progress&, std::string_view unlock_date)` → `"UNLOCKED · 12 DEC 2026"`, `"63 / 100"`, or `"LOCKED"`.
    - `std::string header(int unlocked)` → `"TROPHY CABINET · 14 / 25"`.
    - `std::string tile_description(int unlocked)` → `"14 of 25 trophies"`.
    - `std::pair<std::string,std::string> popup_text(std::span<const std::string_view> ids)` (title and body, capped at 4000 bytes on a line boundary).
    - `std::string toast_detail(std::string_view id)`.
    - `std::string date_text(std::string_view yyyy_mm_dd)` → `"12 DEC 2026"`.

- [ ] **Step 1: Write failing tests:**
  - `title_needs_half_the_rounds`: counted 11 of 24 → none, with `why` containing `"counted 11 of 24 rounds, needs 12"`; 12 of 24 → `world_champion`.
  - `giant_killer_bottom_three`: the player's team at index 7 of 10 → yes; index 6 → no; no snapshot → no, with `why` `"no season-start snapshot"`.
  - `constructors_only_my_team`
  - `season_start_round_trip`
  - `row_value_forms`
  - `header_and_tile`
  - `popup_one_and_many`: 1 id → title `"TROPHY UNLOCKED"`; 3 ids → `"3 TROPHIES UNLOCKED"`, 3 body lines.
  - `popup_cap` (Review Focus 5): all 25 ids fit under 4000 bytes and the body ends on a whole line.
  - `toast_under_200`
- [ ] **Step 2:** Run. Expected: fail.
- [ ] **Step 3:** Implement.
- [ ] **Step 4:** Run. Expected: pass.
- [ ] **Step 5:** Commit `career titles and text`.

### Task 6: The screen, the route and the tile

**Files:**
- Create: `ui/trophy_cabinet.ui`, `registry/ui.json`, `tools/screen/build_screen.py`, `tools/screen/README.md`.
- Staged inputs (read-only, not committed): the generated `swofty_addon_<n>.ui` from Brad's game folder `swofty/ui/`, and the stock `2025_asset_groups/ui_package` archive the ADDON SETTINGS pages are built from.

**Interfaces:**
- Produces the leaves Task 8 writes, all text unless noted:
  - `view_model_data.hud_tc_title` (the header)
  - `view_model_data.hud_tc_r<NN>_label`, `_value` and `_help` for NN = 00..24
  - `view_model_data.hud_tc_r<NN>_unlocked` (bool, if the row template has a state to bind; otherwise omitted)
- Route `open_trophy_cabinet` (`clone_of: "mail_container"`), screen key `trophy_cabinet` (flow `flow_options`, anchor `settings_container`, no `view_model`), tile `trophy_cabinet_tile` (place `home`, title `{ "literal": "TROPHY CABINET" }`, route `moorzii.trophy-cabinet/open_trophy_cabinet`).

- [ ] **Step 1:** Ask Brad for read-only access to `D:\SteamLibrary\steamapps\common\F1 25` (one folder request, with a reason) and stage the generated ADDON SETTINGS page and the archives it names. If no generated page exists yet, use `swoftylauncher/tools/swofty_settings.py` to generate one from the staged stock files.
- [ ] **Step 2:** Write `build_screen.py`. It loads the page with `pkg.py`, keeps one root screen, sets the title binding to `#view_model_data.hud_tc_title`, makes 25 rows bound to `hud_tc_r<NN>_*` (clone rows with `uinode.clone_node`, then `fix_ids`), removes `swofty_next` / `swofty_prev` / `swofty_set` commands, keeps Back, and writes `ui/trophy_cabinet.ui`.
- [ ] **Step 3:** Run `python3 -I swoftylauncher/tools/uitree.py -f ui/trophy_cabinet.ui`. Expected: one root, 25 rows, no `swofty_` commands.
- [ ] **Step 4:** Run `python3 -I swoftylauncher/tools/uicheck.py` (or `cargo run --release -p swofty-core --example ui_check` when the Python checker doesn't cover screens) against the stock page. Expected: 0 hard findings. List the warnings in ROADMAP.md.
- [ ] **Step 5:** Write `registry/ui.json` with the three records. Confirm from `docs/std/build.md` that `registry/*.json` is picked up without a manifest entry; otherwise add what the manifest needs.
- [ ] **Step 6:** Commit `trophy cabinet screen, route and home tile`.

### Task 7: Icon

**Files:**
- Create: `icon.png` (512 × 512), `tools/icon/make_icon.py`.

- [ ] **Step 1:** Draw with cairo: a near-black (#15151E) square, a flat white trophy cup silhouette centred at about 60% height, and a thin F1-red (#E10600) base line. No text.
- [ ] **Step 2:** Look at it at 512 px and 64 px with Read. Expected: the cup reads clearly at 64 px.
- [ ] **Step 3:** Commit `icon`.

### Task 8: Native glue

**Files:**
- Modify: `native/src/trophy_cabinet.cpp`.
- Test: `tests/syntax.sh`.

**Interfaces:**
- Consumes: everything above.
- Behaviour:
  - Settings via `SWOFTY_SETTING` for the three option ids.
  - On load: storage, `load_*`, `derive`, then `newly_unlocked`. Anything new is appended with source `history` and not announced. Log the counts.
  - `session.start` → `RaceTracker::begin` with a `Context`:
    - mode and career key from `career::state()`, `humans` from the same;
    - `season_index` and `season_year` from `standings::season()`;
    - `multiplayer_route` from `flow.state` names seen since `fe_home` (state names logged under the detailed log);
    - `dev` and `any_length` from the dev files and the setting;
    - `session_id` = start time in ms;
    - the teammate from Teammate Tracker's `pick_teammate` rule (same team key, the other racer).
  - `on_frame` → build a `SessionSnap` from `live::session()`, `live::car`, `live::car_detail`, `live::weather`, `live::team_badge` (`"my_team"` when empty in a My Team career); call `frame`; append any `LapLed`; if the derived Leader of the Pack becomes unlocked, toast it (notifications on).
  - `session.end` (a 1 → `restart`; a 0/2 → `settle`) → append the `RaceRecord` or log `race not counted: <name>`, derive (`include_dev` while a dev switch is on), collect new ids, append them to `trophies.csv` (with the dev marker under a dev switch), and keep them pending for announcement. With `notifications` off, everything is still recorded and nothing is shown. When the HUD is hidden by `SWOFTY_LIVE_HUD_MENU` (or at `session.unload` if that never happens), show one popup. Log which trigger fired.
  - Career: on a standings `seq` change, snapshot the season start while `scored == 0`; when `complete`, run `titles_earned` and announce through the popup.
  - Leaves: publish the header and rows with `hud::Leaves` (prefix `view_model_data.hud_tc_`) whenever progress changes and on `generation()` change. Under `dev_preview.txt`, publish everything unlocked with fake dates and write nothing.
  - Logging: `[trophy-cabinet v1.0.0(-tag)]`. Always log one summary line per race and each unlock. With the detailed log on, also log `detail()`, every `Progress.verdict`, the car flags at lights out, and wetness and track name samples.
- [ ] **Step 1:** Implement.
- [ ] **Step 2:** Run `tests/syntax.sh`. Expected: `syntax ok (test and release builds)`.
- [ ] **Step 3:** Run `tests/run.sh`. Expected: all pass.
- [ ] **Step 4:** Commit `native glue`.

### Task 9: PC build files and first install

**Files:**
- Create (PC only): `C:\F1ModDev\TrophyCabinet\BUILD_TEST.bat`, `BUILD_RELEASE.bat`, adapted from Teammate Tracker's (`D:\Swofty` with `%LOCALAPPDATA%\Swofty` fallback; zig `c++ -target x86_64-windows-gnu -std=c++23 -O2 -shared`; installs the DLL, swofty.json, README, icon, `registry/` and `ui/` into `addons\moorzii.trophy-cabinet\`).

- [ ] **Step 1:** Request access to `C:\F1ModDev` (if not connected), and stage Teammate Tracker's two .bat files as the template.
- [ ] **Step 2:** Write the .bat files and copy the repo's sources to the PC folder with `device_commit_files`. Check the md5 of each file on the device afterwards.
- [ ] **Step 3:** Tag the test build `v1.0.0-tc1` (copy to `trophy_cabinet_tc1.cpp`; `BUILD_TEST.bat` names it).

### Task 10: Brad's three test sessions

For each session: tell Brad exactly what to do, then read `loader.log` (`[trophy-cabinet`, `[ui]`, `[hud]`, `[popup]`, `[storage]`) yourself and confirm from the lines.

- [ ] **Session 1, the screen:** with `dev_preview.txt` present, launch, open the TROPHY CABINET tile, scroll the list, press Back. Pass: `registered screen trophy_cabinet`, `root 'trophy_cabinet' built with result 0x0`, the leaves applied, no `rejected` lines, and Brad's screenshot shows 25 rows with header `25 / 25`.
- [ ] **Session 2, a 1-lap Instant Race at Monaco:** with `dev_any_length.txt`, the detailed log on and `dev_preview.txt` removed, try to win. Confirm from the log:
  - the car flags (every AI car has `ai_driving`);
  - the wetness value scale;
  - the internal track name (fix the Monaco match if it differs);
  - `total_laps`;
  - flow-state names (none matches the multiplayer word list);
  - the race summary line and every verdict;
  - the toast and popup lines, and which trigger fired. Brad's screenshot of the popup.
- [ ] **Session 3, a career race:** a 1-lap or 5-lap Driver Career race with the dev file present. Confirm: mode `dc`, the career key, the season index and year, the season-start snapshot line, and no co-op exclusion.
- [ ] After each session: fix anything found under a new tag (`tc2`, …), delete superseded test sources on the PC, and record the findings in ROADMAP.md. Remove the dev files at the end.

### Task 11: Release build

- [ ] **Step 1:** Set `compat.launcher` to `>=` the version in the last `started` line of `D:\Swofty\state\launcher-app.log`. Write README.md (what it does, the 25 trophies, settings, a "for testers" section on the dev files, and the changelog `1.0.0`). Remove the version tag from the log strings.
- [ ] **Step 2:** Brad runs `BUILD_RELEASE.bat`, launches once, and opens the screen. Read the log: `v1.0.0`, screen built, no errors.
- [ ] **Step 3:** Build `release/TrophyCabinet-v1.0.0.zip` (README.md, swofty.json, LICENSE, icon.png, `native/trophy_cabinet.dll`, `registry/`, `ui/`) and `release/release-notes-v1.0.0.md`, whose install line is "from Swofty Launcher, or download the zip from GitHub: https://github.com/Moorzii/F1-25-Trophy-Cabinet/releases".

### Task 12: Publish

- [ ] **Step 1:** Ask Brad to approve creating the public GitHub repo `Moorzii/F1-25-Trophy-Cabinet` and pushing to it. On his yes: create it, push `next`, fast-forward `main` to `next` and push. Brad creates tag `v1.0.0` in the GitHub release UI.
- [ ] **Step 2:** Draft the Swofty Addon Browser text (the spec's short description, plus a Swofty changelog line) and the OverTake post in BBCode, titled `Trophy Cabinet [Swofty Addon] - 25 Offline Achievements for F1 25`. Pick 3–4 screenshots from the test sessions (under 5 MB each) and save them to `C:\Users\Brad\Downloads\Trophy Cabinet previews`.
- [ ] **Step 3:** Hand Brad the upload steps.
