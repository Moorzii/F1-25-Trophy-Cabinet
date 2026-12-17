# Trophy Cabinet 1.1 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add 10 trophies (30 → 40), a STATS section in the cabinet overlay, and keep every 1.0 unlock.

**Architecture:** Extend the existing catalogue, `derive()` and RaceRecord (version 3, adding `teammate_pos`). Stats are a pure function over the race history (`stats.hpp`) that the cabinet model turns into a ninth section drawn by `cabinet_draw.hpp`. Everything new is host-tested with clang. The glue in `trophy_cabinet.cpp` only wires it up.

**Tech Stack:** C++23 header-only logic, zig `c++ -target x86_64-windows-gnu`, Swofty overlay SDK, Python + cairo for the icons.

**Spec:** `docs/superpowers/specs/2026-12-17-trophy-cabinet-1.1-design.md`

## Global Constraints

- Bindings and the Swofty SDK only. No new hooks, no pattern scans, no hard-coded addresses. Guard every registration with a resolve check.
- Offline single player only. No pack-specific code, names or years. Hometown Hero maps stock team families only.
- Trophy ids are stable storage keys: never rename or reorder the existing 30. New ids go before `hall_of_fame`, which stays last.
- Dev records (`dev = y`) never count in release builds.
- Test builds use `kVersion = "v1.1.0-tc<N>"`. The release uses `"v1.1.0"`, and swofty.json gets `"version": "1.1.0"`.
- Every PC handover: commit via device_commit_files, then check the md5 on the device.

## Review Focus

1. **A 1.0 player with Hall of Fame:** it must stay lit at 30/39 others and show "EARNED IN 1.0 (30 TROPHIES)". Pinned in Task 3.
2. **Old races.csv (v1/v2 lines):** they still load, with `teammate_pos` 0, and Lone Wolf never unlocks from them. Pinned in Tasks 1 and 2.
3. **The first load of 1.1 over a big history:** retroactive unlocks are written once, silently, with no cards and no popup. Pinned in Task 2 (newly_unlocked) and checked in the Task 7 log.
4. **An empty history:** Stats shows dashes and "Race to start your stats.", not zeros or a crash. Pinned in Task 4.
5. **Teams and tracks outside the stock list:** Hometown Hero is simply false, with no crash and no false positive. Pinned in Task 2.

---

### Task 1: RaceRecord version 3 with `teammate_pos`

**Files:**
- Modify: `native/src/records.hpp`, `native/src/race_tracker.hpp`
- Test: `tests/records_tests.inc`, `tests/tracker_tests.inc`

**Interfaces:**
- Produces: `RaceRecord::teammate_pos` (int; 0 = unknown/no teammate, 99 = teammate didn't finish, else 1..N). `to_line` writes `version = 3` with 24 fields. `race_from_line` accepts v1 (21), v2 (23) and v3 (24).

- [ ] **Step 1: Write the failing tests**
  - `records_v3_round_trips_teammate_pos`: a record with `teammate_pos = 12` → `to_line` → `race_from_line` gives 12, version 3, 24 fields.
  - `records_v2_line_loads_with_teammate_pos_zero`: an existing v2 sample line parses, with `teammate_pos == 0`.
  - `tracker_records_teammate_finish`: teammate classified P11, status 3 → `teammate_pos == 11`. Teammate status 4 → 99. No teammate → 0.
- [ ] **Step 2: Run** `bash tests/run.sh` → Expected: the 3 new tests FAIL (no field).
- [ ] **Step 3: Implement.** Add the field. `to_line` sets `version` to 3 and appends `,teammate_pos`. The parser accepts `(version == 3 && f.size() == 24)`. The tracker sets the field next to `beat_teammate` from `mate_pos_` / `mate_status_` (status 3 → pos, 4–7 → 99, no teammate → 0). Fix the existing test that expects 23 fields from `to_line`, and ledger it as a ruling.
- [ ] **Step 4: Run** `bash tests/run.sh` → Expected: 0 failures.
- [ ] **Step 5: Commit** `records: v3 adds teammate_pos`.

### Task 2: Catalogue and derive() for the 10 trophies

**Files:**
- Modify: `native/src/catalogue.hpp`, `native/src/trophies.hpp`
- Test: `tests/trophies_tests.inc`

**Interfaces:**
- Consumes: `RaceRecord::teammate_pos` (Task 1).
- Produces: `kTrophyCount = 40`. The new ids, in catalogue order inside their category groups:
  - Wins, after rain_master: `pole_sitter` (10, bronze), `unstoppable` (0, gold), `storm_chaser` (5, silver).
  - Perfection, after purple_patch: `clean_streak` (0, silver).
  - Places, after time_traveller: `hometown_hero` (0, bronze).
  - Milestones, after last_lap_hero: `podium_run` (0, silver), `comeback_kid` (0, gold), `marathon_man` (0, silver).
  - Rivals, after journeyman: `lone_wolf` (0, silver), `loyalty` (20, silver).
  - Names and descriptions: the spec table, e.g. "POLE SITTER" / "Win from P1 on the grid 10 times.".
- Also produces `inline bool home_race(std::string_view team_family, std::string_view track)` in trophies.hpp, using the spec's table: ferrari → monza or imola; mclaren, williams, mercedes, aston_martin, red_bull, alpine → silverstone; racing_bulls → imola; haas, cadillac → austin; anything else → false. Case-insensitive.

The array order changes the positions in `derive()`'s output. Nothing may index it by a fixed position (Hall of Fame uses `out.back()`). Check with grep.

- [ ] **Step 1: Write the failing tests**, one per trophy with a pass case and a near-miss:
  - `pole_sitter_counts_wins_from_grid_p1`: 9 vs 10.
  - `unstoppable_needs_five_wins_in_a_row`: a run of 4 vs 5.
  - `storm_chaser_counts_wet_wins`: 4 vs 5.
  - `clean_streak_needs_five_clean_finishes_in_a_row`: a DNF breaks the run.
  - `hometown_hero_ferrari_at_monza`: true. `hometown_hero_unknown_team_never`: the team "force_x_08" at silverstone → false.
  - `podium_run_needs_five_podiums_in_a_row`.
  - `comeback_kid_needs_p20_or_lower_in_a_win`: 19 vs 20.
  - `marathon_man_needs_300_km_finished`: 299.9 vs 300.0, and a DNF at 305 → false.
  - `lone_wolf_teammate_outside_top_ten`: teammate_pos 11 → yes, 10 → no, 99 → yes, 0 → no.
  - `loyalty_counts_wins_per_team_family`: 20 with red_bull_25 and red_bull_26 mixed → yes. 19 + 1 other → no.
  - `hall_of_fame_needs_39`.
  - Update `catalogue_has_30_unique_ids_and_old_order_kept` → `catalogue_has_40_unique_ids_and_old_ids_kept`: the 30 old ids keep their relative order, and hall_of_fame is last.
- [ ] **Step 2: Run** → Expected: the new tests FAIL.
- [ ] **Step 3: Implement** the catalogue entries and the derive cases. Use `longest_run` with new predicates (`is_podium`, `clean_finish`) and per-family win counts (`std::map<std::string,int>`). Verdicts follow the 1.0 style ("best run of wins 3").
- [ ] **Step 4: Run** → Expected: 0 failures. Fix any other tests that hard-code 30 (cabinet, present) only where the count is the subject, and ledger it.
- [ ] **Step 5: Commit** `trophies: 10 new trophies (40)`.

### Task 3: Stored unlocks stay lit; the Hall of Fame 1.0 marker

**Files:**
- Modify: `native/src/cabinet_model.hpp`, `native/src/present.hpp`
- Test: `tests/cabinet_tests.inc`, `tests/present_tests.inc`

**Interfaces:**
- Produces: in `build_cabinet`, a card is lit when `p.unlocked || u != nullptr` (a non-dev stored unlock). Counts (`got`, `tier_got`, `unlocked`) follow lit. For `hall_of_fame` lit by a stored unlock while `!p.unlocked`, `line2 = "EARNED IN 1.0 (30 TROPHIES)"`. `Cabinet::total` = 40. `screen_title` shows "/ 40" (it derives from kTrophyCount).

- [ ] **Step 1: Write the failing tests**
  - `stored_unlock_keeps_card_lit`: progress says not unlocked, unlocks has `world_champion` → the card is lit and counted.
  - `hall_of_fame_from_1_0_shows_marker`: unlocks has hall_of_fame, progress has 29 others → lit, `line2 == "EARNED IN 1.0 (30 TROPHIES)"`.
  - `dev_unlock_does_not_light`: a dev-stamped unlock → dim.
  - Update the totals checks to 40.
- [ ] **Step 2: Run** → Expected: FAIL.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** → Expected: 0 failures.
- [ ] **Step 5: Commit** `cabinet: stored unlocks stay lit; Hall of Fame 1.0 marker`.

### Task 4: Stats model

**Files:**
- Create: `native/src/stats.hpp`
- Test: `tests/stats_tests.inc` (include it from `tests/logic_test.cpp`)

**Interfaces:**
- Produces:
  ```
  struct StatLine { std::string label, value, explain; };
  struct StatGroup { std::string name; std::vector<StatLine> lines; };
  std::vector<StatGroup> build_stats(std::span<const RaceRecord> races, std::span<const LapLed> laps, bool include_dev);
  ```
  - The groups, in order:
    - "TOTALS": RACES, WINS, PODIUMS, POLES, LAPS LED, FASTEST LAPS, WET WINS, DISTANCE.
    - "FAVOURITES": MOST RACED, BEST TRACK, BEST TEAM.
    - "STREAKS": WINS IN A ROW, PODIUMS IN A ROW, FINISHES IN A ROW.
  - Values: integers as text, and distance as "1,234 KM" (rounded, with a thousands comma). Tracks and teams are shown as upper-case keys with `_` → space; team families have no year.
  - Ties: the most recent race wins. Empty history: every value is "-", and `build_stats` returns the same groups.
  - `explain` is one plain sentence per line, e.g. "Races started from P1 on the grid."

- [ ] **Step 1: Write the failing tests**
  - `stats_empty_history_shows_dashes`.
  - `stats_totals_count_release_races_only`: a dev race is excluded.
  - `stats_distance_formats_with_comma`: 1234.4 → "1,234 KM".
  - `stats_best_track_tie_goes_to_most_recent`.
  - `stats_best_team_uses_family`: red_bull_25 + red_bull_26 → "RED BULL".
  - `stats_streaks_match_derive_runs`.
- [ ] **Step 2: Run** → Expected: compile failure / FAIL.
- [ ] **Step 3: Implement** (reuse `team_family` and the `derive_detail` predicates; no duplication of the run logic).
- [ ] **Step 4: Run** → Expected: 0 failures.
- [ ] **Step 5: Commit** `stats: the stats model`.

### Task 5: The STATS section in the cabinet

**Files:**
- Modify: `native/src/cabinet_model.hpp`, `native/src/cabinet_draw.hpp`, `native/src/trophy_cabinet.cpp`
- Test: `tests/cabinet_tests.inc`

**Interfaces:**
- Consumes: `build_stats` (Task 4).
- Produces:
  - `CabSection::stats` (bool) and `CabSection::groups` (`std::vector<StatGroup>`).
  - `build_cabinet(..., std::span<const StatGroup> stats)` appends "STATS" after SEASONS. Its summary is the "WINS N, PODIUMS N" text, or "NO RACES YET".
  - In the stats section, `CabNav::card` indexes the flat list of lines, up and down move by one, and left and right do nothing.
  - `cabinet_hit` maps a click on a line to its index.
  - The draw: the grid area shows the groups as headed lists (label left, value right, in the card row style, 44 px rows). The details panel shows the selected line's label, value and `explain`.
  - With an empty history, the panel says "Race to start your stats."
  - `publish_cabinet()` passes `build_stats(s.races, s.laps, s.dev)`.

- [ ] **Step 1: Write the failing tests**
  - `stats_section_is_last_and_navigates_lines`: down ×3 → card 3, and right → unchanged.
  - `stats_click_selects_line`.
  - `stats_empty_panel_message`.
- [ ] **Step 2: Run** → Expected: FAIL.
- [ ] **Step 3: Implement** the model, nav and hit test, then the draw. Render with `tools/card/render_cabinet.sh` (with a stats fixture) and look at the PNG: it must match the 1.0 cabinet style, with no overlaps at 1080p and nothing clipped above the stock Back.
- [ ] **Step 4: Run** `bash tests/run.sh` and `bash tests/syntax.sh` → Expected: 0 failures, "syntax ok (test and release builds)".
- [ ] **Step 5: Commit** `cabinet: STATS section`.

### Task 6: Icons, registry slices and docs

**Files:**
- Modify: `tools/icon/make_icons.py` (10 new glyph functions), `registry/ui.json` (20 new slices), README.md, `docs/release/v1.1.0-drafts.md` (create), swofty.json description ("Earn 40 trophies…").
- Test: a script check that every `tc_<id>_{lit,dim}` for the 40 ids plus the 3 season icons exists in `ui/icons` and in `registry/ui.json` (83 slices).

- [ ] **Step 1: Write the check** in `tests/assets.sh` and run it → Expected: FAIL (20 missing).
- [ ] **Step 2: Draw the glyphs**, in the 1.0 style:
  - pole_sitter: a "1" over a grid slot
  - unstoppable: a double chevron with a star
  - storm_chaser: a cloud with rain
  - clean_streak: a shield with a tick
  - hometown_hero: a house with a flag
  - podium_run: a stepped podium
  - comeback_kid: a U-turn arrow
  - marathon_man: a stopwatch
  - lone_wolf: a wolf head silhouette (original geometric shapes)
  - loyalty: a badge with a heart

  Generate the contact sheet and look at it.
- [ ] **Step 3: Add the slices** by generating them from the catalogue (a small `tools/icon/slices.py` that writes the `ui.texture_slice` block), so ui.json can't drift.
- [ ] **Step 4: Run** `bash tests/assets.sh` and `python3 tools/uicheck.py` (the launcher's) → Expected: OK.
- [ ] **Step 5: Update the docs** (README trophy list and STATS, the drafts for GitHub, Swofty, OverTake). **Commit** `assets and docs for 1.1`.

### Task 7: Test build on the PC, then release

- [ ] **Step 1:** Set `kVersion = "v1.1.0-tc1"`, then copy trophy_cabinet.cpp, the changed headers, icons, registry, README and swofty.json to `C:\F1ModDev\TrophyCabinet`, checking the md5s. Brad runs BUILD_TEST.bat, turns the launcher off and on, and opens the cabinet.
  - Expected in the log: `cabinet: N / 40`, with the history's retro unlocks written once with source `history`, and no cards.
  - Expected on screen: STATS shows his real numbers, and new trophies are lit where his history qualifies.
- [ ] **Step 2:** DEV_ANY_LENGTH_ON, then win a wet 1-lap race twice with the same team. Expected: cards only for genuinely new unlocks. Brad then runs DEV_OFF.bat.
- [ ] **Step 3:** The final whole-branch review (a fresh reviewer, the most capable model), and the fix pass.
- [ ] **Step 4:** Set `kVersion = "v1.1.0"` and swofty.json to 1.1.0. Brad runs BUILD_RELEASE.bat and checks the cabinet. Build `release/TrophyCabinet-v1.1.0.zip` (the 1.0 layout plus the new icons), plus the notes. Fast-forward main and push. Then hand over the upload steps and the changelogs.
