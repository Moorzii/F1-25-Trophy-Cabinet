# Trophy Cabinet: design (v1.0.0)

Date: 13 Dec 2026. Author: Claude, with creative control handed over by Brad (Moorzii).
Id: `moorzii.trophy-cabinet`. Repo: `Moorzii/F1-25-Trophy-Cabinet` (to create). PC dev folder: `C:\F1ModDev\TrophyCabinet`.

## Intent

An offline achievements system for F1 25 through the Swofty Launcher. You earn 25 trophies for real feats in Grand Prix, Instant Race, Driver Career and My Team. Each unlock is announced by the game's own UI: a race HUD notification while you're on track, or a game popup on the results screen for anything decided at the flag. You browse the collection on its own screen, opened from a TROPHY CABINET tile on the main menu.

Why: it's Brad's next addon after Teammate Tracker (his most popular). No achievements addon exists on the Swofty Addon Browser or OverTake. Teammate Tracker was delisted because its card looked generic, so **everything a player sees is drawn by the game's own UI** (toast, popup, a screen copied from the game's settings page, a home tile). Nothing is custom-drawn.

Success: it looks stock in every screenshot, is approved on the Addon Browser first time, gets strong first-week downloads, and Brad can test it in a few short sessions.

## Goals

- 25 trophies that are detected reliably from documented Swofty data on Steam F1 25 1.0.145 (depot 26566308).
- Native presentation only: `swofty/hud.hpp` toast, `swofty/popup.hpp` popup, a `ui.screen` copied from the launcher's ADDON SETTINGS page, a `ui.tile` on the home screen.
- Read-only: it never changes gameplay, saves or game settings.
- Very little testing on Brad's side: pure logic host-tested in the cloud, the screen checked against the engine's UI rules in the cloud, a verbose log that explains every trophy decision, and a dev switch to see the screen fully unlocked without racing.

## Non-goals (v1)

- Trophy icons and a badge grid (a 1.x upgrade, modelled on Customisation → Badges).
- Trophies for qualifying-only feats, Time Trial, Braking Point or F2-specific feats.
- Reading AI difficulty or assists (no documented source; races count whatever they are).
- Sharing or syncing trophies anywhere (no network, no launcher page).

## Anti-goals (a failure even if it works)

- Anything that looks custom-drawn or "web-style". No overlay, no hud.slot, no D3D.
- Counting online, LAN-room, co-op or split-screen races.
- Pack-specific code, names or text. Eras, teams, drivers and tracks are read from what the game has loaded.
- Notifications every race. Players liked things that pop up when they matter.
- A trophy awarded wrongly. When in doubt, don't award, and log why.

## Constraints (from the docs, checked 13 Dec 2026 against launcher 1.11.9)

- Hooks: launcher bindings and Swofty libraries only (`api->resolve`, guarded). No pattern scanning or hard-coded addresses. Check memory before reading.
- Toasts (`hud::toast`): drawn only while the race HUD is on screen. At most 8 queued, 200 bytes per string. F1 25 cuts to the celebration at the flag, so a toast posted after the finish is not seen.
- Popup (`popup::show`): one OK button, 4000 bytes, `\n` line breaks, at most 8 queued, and the same text isn't queued twice. It draws over the current screen.
- Live state (`swofty/live.hpp`, feature `telemetry`): grid slot, position, result status, warnings, track-limit warnings, time penalties, drive-throughs and stop-gos, fastest lap (memory on Steam), lap counter, tyre letter, internal track name, `total_laps` and track length, weather rainfall and track wetness (verified on 1.0.145). None of these needs the game's UDP output. **Don't use `session.penalty` or `session.classification`:** they need UDP output on.
- Career (`swofty/career.hpp`, `swofty/standings.hpp`): career mode and key, number of humans, drivers' and constructors' standings, `complete()` at the season's last main race, and the constructors' table holding the season-start order before the first scored session.
- Storage (`swofty/storage.hpp`): per-addon files that survive rollbacks and addon updates.
- Screens and tiles (`ui.screen`, `ui.route`, `ui.tile` registry records, launcher 1.10.109+): only `flow_options` screens get flow entries. Start from a copy of a launcher ADDON SETTINGS page. A rejected node blanks the whole screen, so the screen must pass `ui_check` against the stock archives. The screen's data comes from view-model leaves the native code writes (`ui::set_text` / `hud::Leaves` under `view_model_data.hud_tc_*`), as Progressive Career's Team HQ tab does. Not `"view_model": true`: the core attaches one only to `swofty_addon_` names.
- Swofty launched F1 25 Multiplayer (LAN rooms) and Co-op careers in 1.11.0 (12 Dec). No documented "this session is online" flag exists.

## Approaches considered

1. **A trophy list screen built from the game's own settings page (chosen).** It reuses the ADDON SETTINGS page the launcher generates from stock screens: one row per trophy, data-bound rows, proven by every addon's settings page. It looks stock by construction and has the lowest test burden. The trade-off is no icons.
2. **A badge grid modelled on Customisation → Badges.** This feels most like a trophy cabinet, but it needs 25 stock-looking icons, texture slices, grid navigation and a less proven screen copy, so it means more in-game test rounds. Deferred to 1.x.
3. **An ADDON SETTINGS row that opens a popup listing the collection.** Least work, but plain text, paging, and it feels like a workaround. Rejected; the popup is kept for announcements only.
4. (Also ruled out: a Swofty Launcher sidebar page. It isn't in-game and needs a separate helper program.)

Brad chose "go the distance" (its own screen) and handed the remaining calls to Claude, who picked 1.

## What the player sees

### Main menu
A **TROPHY CABINET** tile (`ui.tile`, place `home`) with the description "14 of 25 trophies". The description is written by native code; if a live description isn't possible, it falls back to the static text "Your offline achievements". The tile has no image in v1 unless a stock slice fits; the builder decides.

### The Trophy Cabinet screen
A copy of the ADDON SETTINGS addon page, renamed `trophy_cabinet`. Title: `TROPHY CABINET  ·  14 / 25`.

```
TROPHY CABINET · 14 / 25
─────────────────────────────────────────────
GRAND SLAM                 UNLOCKED · 12 DEC 2026
FROM THE BACK                          LOCKED
CENTURION                            63 / 100
MONACO CROWN               UNLOCKED · 03 DEC 2026
...
[focused row's help]  Win from P15 or lower on the grid.
```

- 25 rows, ordered by category (Wins, Perfection, Places, Milestones, Rivals, Career, then Hall of Fame). Unlocked trophies show date unlocked, counters show progress, and the rest show LOCKED.
- The help area of the focused row (the place an addon option shows its description) explains how to earn the trophy. If the copied page has no per-row help, the builder puts the condition in the value text of locked rows instead.
- Pressing a row does nothing (Left/Right commands are removed or harmless). Back returns to the main menu, or to the anchor screen if that's what the flow allows.
- Text is upper case, as on the game's own pages. English only in v1.

### On track
A race HUD toast: main line `TROPHY UNLOCKED`, second line the trophy name (for example `LEADER OF THE PACK`), 5 s, default icon. Only trophies settled while the HUD is visible toast. In v1 that's Leader of the Pack, the only trophy built from laps rather than results.

**Laps led are real the moment they're driven.** A lap led is recorded when you cross the line in P1, in any session that passes every "when a race counts" check knowable at lights out (mode, exclusions, length from `total_laps`). It's kept even if you later quit, retire or restart. The same lap number is counted once per session, so a flashback can't add it twice. A restart is a new session, so laps you drive again do count again: you did drive them. This means a mid-race unlock is never taken back, and the toast is never a lie. Every other trophy settles at the flag.

### After the race
A game popup once the race is over and the HUD is hidden by a menu (the results screen):
```
TROPHY UNLOCKED
GRAND SLAM — pole, win, fastest lap and every lap led.
CLEAN SHEET — a race with no warnings or penalties.
```
One popup per race lists every trophy settled at the flag (title `TROPHY UNLOCKED`, or `2 TROPHIES UNLOCKED`). No popup when nothing was unlocked.

## When a race counts

A race counts only if all of the following hold. Each check is logged by name when it fails.

- Session type 15–17 (race; sprints count as races).
- `live::session().game_mode` is Grand Prix (Time Trial excluded).
- There is a player car (`player >= 0`; split screen reads as none).
- Not a co-op career (`career::state().humans <= 1`).
- No other human in the session. Nobody will test a real LAN room or co-op race before release, so two independent witnesses apply, and **either one** stops the race counting (fail closed):
  1. **The cars:** every racer except the player has `SWOFTY_LIVE_CAR_AI_DRIVING` set, sampled over the race. The flags of every car are logged once at lights out in every test.
  2. **The route there:** the session was reached through a multiplayer path. The addon subscribes to `flow.state` and remembers whether any state whose name contains `Lobby`, `Online`, `Multiplayer`, `Network` or `Lan` (case-insensitive) entered since the last return to the main menu (`fe_home`). The detailed log lists every flow-state name seen, so the first test confirms that an offline Grand Prix, Instant Race and career pass through none of these. If one does, the plan narrows the word list using the names from that log.
  The career `humans` check above stays as a third witness for co-op.
- Race length is at least the "Minimum race length" setting. **25% or longer** (default) means `total_laps × track_length_m ≥ 60 km`, which a 25% race at every stock circuit passes (the shortest is Monaco at 20 laps × 3.337 km = 66.7 km). "Any length" counts every race. `total_laps` comes from memory on Steam 26566308; if it's unavailable, the race doesn't count under the 25% setting.
- The player saw the flag: `result_status` reached finished (3), DNF (4), DSQ (5), NC (6) or retired (7) before `session.end`. A quit mid-race (no final status) is **not a race**: nothing is recorded and streaks are untouched.

Grand Prix includes Instant Race (it runs Grand Prix sessions). Driver Career and My Team are detected with `career::state()`.

## Edge cases

- **Restart** (`session.end` with `a == 1`): the attempt is thrown away and nothing is recorded.
- **Flashback:** lap samples are stored per lap number and overwritten when a lap is driven again, so a rewound lap is re-sampled. Values are only sampled while the HUD is visible (not during the flashback replay).
- **Retire, DNF, DSQ, NC:** a race that counts, finished = no. It breaks Hat-trick and Iron Man, and can't earn race-result trophies.
- **Penalties applied at the end:** the result is settled from the last reading before `session.end`, after F1 25 has simulated the rest of the race. The position at the moment you cross the line is only provisional.
- **Season packs, track addons, classic seasons:** nothing pack-specific. Circuits are counted by the game's internal track name. Teams are counted by the family of their `live::team_badge` key, without a trailing season year ("ferrari_2026" and "ferrari_2017" are one team); My Team counts as one team, "my_team". (Amended 13 Dec after the review.)
- **Seasons (Time Traveller):** a career season counts by its year; a Grand Prix by the content box it loaded (the events Context's content id). The stock Grand Prix box has no known year, so it doesn't count as a season: it would double-count the stock career season. (Amended 13 Dec after the review.)
- **Data missing:** a check whose value isn't available (a clear `have` bit) settles as "unknown", and the trophy isn't awarded. The log says which value was missing.

## The 25 trophies

Ids are stable snake_case keys used in storage. "Win" means P1 with status finished. "Race" means a race that counts (see above).

### Wins
1. **MAIDEN WIN** (`maiden_win`): win a race.
2. **DOUBLE DIGITS** (`double_digits`): win 10 races. Counter.
3. **HAT-TRICK** (`hat_trick`): win three races in a row (consecutive counted races, any mode).
4. **FROM THE BACK** (`from_the_back`): win from P15 or lower on the grid.
5. **PHOENIX** (`phoenix`): win after being P10 or lower at the end of any lap.
6. **RAIN MASTER** (`rain_master`): win a wet race. Wet means you ran intermediates or wets on at least half of the laps you completed, or the track wetness was at least 0.5 on at least half of the lap samples. The exact wetness scale is confirmed from the first test log; the tyre rule stands either way.

### Perfection
7. **GRAND SLAM** (`grand_slam`): start from P1, win, set the race's fastest lap and lead at the end of every lap.
8. **LIGHTS TO FLAG** (`lights_to_flag`): win and lead at the end of every lap.
9. **CLEAN SHEET** (`clean_sheet`): finish a race (25% or longer even with "Any length" set) with zero warnings, zero track-limit warnings, zero time penalties, no drive-throughs and no stop-gos.
10. **PURPLE PATCH** (`purple_patch`): set the race's fastest lap in 10 races. Counter.

### Places
11. **MONACO CROWN** (`monaco_crown`): win at Monaco (the internal track name the game reports for it, confirmed in the first test log; matched case-insensitively on the stock name only).
12. **GLOBETROTTER** (`globetrotter`): win at 10 different circuits. Counter.
13. **GRAND TOUR** (`grand_tour`): win at 24 different circuits. Counter.
14. **TIME TRAVELLER** (`time_traveller`): win in 5 different seasons. The season comes from what the game has loaded: the career's season year (`standings::season().year`) in careers; in Grand Prix, the loaded entrant list's season, **if a documented or binding-backed source exists**. This is spike task 1 of the plan. If the spike finds no clean source for Grand Prix, it counts career seasons only and the description says "in five different career seasons".

### Milestones
15. **CENTURION** (`centurion`): finish 100 races. Counter.
16. **PODIUM COLLECTOR** (`podium_collector`): 25 podiums. Counter.
17. **IRON MAN** (`iron_man`): finish 10 races in a row (no DNF, DSQ, NC or retirement).
18. **LEADER OF THE PACK** (`leader_of_the_pack`): lead 100 laps in total (end of lap in P1, from `laps_led.csv`; see "Laps led are real the moment they're driven"). Counter. It can unlock mid-race, so it toasts.
19. **CHARGE** (`charge`): finish 10 or more places higher than you started.

### Rivals
20. **TEAMMATE DESTROYER** (`teammate_destroyer`): finish ahead of your teammate in 10 races. "Ahead" means a better final position with you finished, or you finished and they didn't. The teammate is found with Teammate Tracker's logic (same team, the other racer). Counter.
21. **JOURNEYMAN** (`journeyman`): win with 5 different teams. Counter.

### Career (Driver Career and My Team, single-human only)
22. **WORLD CHAMPION** (`world_champion`): win a drivers' title. The season is complete (`standings::complete`) and the player's row is P1.
23. **GIANT KILLER** (`giant_killer`): win a drivers' title with a team that was in the bottom three of the constructors' table at the start of that season. Trophy Cabinet snapshots the season-start constructors' order the first time it sees the season with no scored rounds (stored per career key and season index). No snapshot means no award, logged.
24. **CONSTRUCTORS' CHAMPION** (`constructors_champion`): win the constructors' title in My Team.
25. **HALL OF FAME** (`hall_of_fame`): unlock all the other 24.

Career titles are checked whenever the standings snapshot changes (`seq`) while a career is loaded. They announce through the popup, because the title is settled in the menus.

**A title has to be earned on track.** World Champion, Giant Killer and Constructors' Champion need Trophy Cabinet to have counted races (from `races.csv`, same career key and season index) in at least half of that season's rounds (`standings::season().rounds`). So a season of 5% races under the 25% setting, or a season played before installing the addon, doesn't award a title. The log says `world_champion: no (counted 3 of 24 rounds, needs 12)`. Simulated sessions don't count as races, so a season of mostly simulated weekends doesn't qualify either.

## Storage

All files in addon storage, as text, so Brad and players can read them.

- `races.csv`: one line per counted race, appended at settle time. Fields: version, dev (y/n), date, mode (gp/dc/mt), career key, season index, season year, track name, team key, grid, finish position, status, laps, laps led, fastest lap (y/n), wet (y/n), clean (y/n), beat teammate (y/n/-), lowest position at a lap end, length km. This is the source of truth for every race trophy and counter.
- `laps_led.csv`: one line per lap led (dev, date, session id, lap number), appended as it happens. This is the source for Leader of the Pack.
- **Dev races stay out of the real cabinet.** While either dev switch file exists, every line is written with `dev = y`, and unlocks are announced (so the toast and popup can be tested) and written to `trophies.csv` with a `dev` marker. Re-derivation, the screen and the tile ignore every dev line and dev unlock. A test 1-lap win at Monaco never puts Monaco Crown in Brad's real cabinet. Races played with the normal "Any length" setting are real races, not dev.
- `trophies.csv`: one line per unlock: id, date, the race line it came from (or `career`).
- `careers/<key>.txt`: season-start constructors' order per season, and titles already counted.
- On load, trophies are re-derived from `races.csv` and the career files. A trophy the history supports but that's missing from `trophies.csv` is added silently (no announcement). This makes the history robust to a lost write and lets a future trophy list grant retroactively.
- A corrupt line is skipped and counted in the log, never fatal.

## Settings (ADDON SETTINGS)

- **Notifications** (toggle, default on): the toast and the popup. Off still records everything.
- **Minimum race length** (choice: `25% or longer` default, `Any length`).
- **Detailed log** (toggle, default off): every trophy's verdict per race, with the reason it did or didn't unlock.

Hidden dev switches (files in addon storage, not in the UI, documented in the README for Brad only):
- `dev_preview.txt`: the screen shows every trophy unlocked with fake dates, and the tile shows 25 / 25. No data is written.
- `dev_any_length.txt`: same as "Any length", for 1-lap test races without changing settings.

## Logging

Every line starts with `[trophy-cabinet v<version>-<tag>]`.
- Always: load, the screen and tile registration results, per race a one-line summary (`race counted: gp, monaco, grid P3 → P1 finished, led 4/5, FL yes, wet no, clean yes`), or `race not counted: <reason>`, and each unlock.
- Detailed log: one line per trophy per race: `grand_slam: no (grid P3, needs P1)`, `centurion: 63/100`, and car-flag and weather samples at lights out.

## Name, icon and listing text

- Name: **Trophy Cabinet**. Id: `moorzii.trophy-cabinet`.
- Short description (Swofty browser): "Earn 25 trophies for real feats in Grand Prix, Career, My Team and Instant Race. Unlocks pop up in the game's own race HUD, and your collection lives on the main menu."
- OverTake title: "Trophy Cabinet [Swofty Addon] - 25 Offline Achievements for F1 25".
- Icon: a white trophy cup silhouette with a thin F1-red base line on a dark, near-black square. It's flat, like the game's own menu glyphs, with no text. Drawn by Claude at 512 × 512.

## Testing (designed for very little time on Brad's PC)

In the cloud:
- Host tests of the trophy engine against `swofty/fake_live.hpp` and `fake_standings.hpp`. Every trophy gets a passing and a failing race, plus restart, flashback rewind, quit, DNF, missing data, the online/co-op exclusions and re-derivation from `races.csv`.
- `ui_check` of the built screen against the stock archives (staged read-only from Brad's game folder). The screen copy is diffed against the ADDON SETTINGS page it came from.
- Syntax compile of the DLL source against the SDK headers with stub Windows headers, as Teammate Tracker's `tests/syntax.sh` does.

On Brad's PC (target: three short sessions):
1. Build, launch with `dev_preview.txt`, open the tile and screen, scroll, back out. Screenshot.
2. A 1-lap Instant Race at Monaco with `dev_any_length.txt` and the detailed log on: try to win. Read the log together: car flags, wetness scale, track name, total laps, verdicts, popup.
3. A short career race (1-lap or 5-lap). Read the log for career detection and the standings snapshot.

## Where the plan stops

The plan runs through release, following the Instant Race release checklist:
- Create `Moorzii/F1-25-Trophy-Cabinet`. Claude asks Brad before creating the repo or doing the first push.
- Package the zip and write the release notes.
- Commit and push the checked release build to GitHub before handing over upload steps.
- Draft the Swofty Addon Browser and OverTake (BBCode) text.
- Pick screenshots from the test sessions.

Brad does the uploads to the Addon Browser and OverTake, and creates the GitHub release tag through the web UI (tag pushes from the cloud are refused).

## Left to the builder

- The exact ADDON SETTINGS page file to copy, and how its rows bind (read from the staged generated page).
- Whether the tile description can be live, and whether a stock image slice suits the tile.
- The popup's trigger moment (the first frame after the flag where the HUD is hidden by `SWOFTY_LIVE_HUD_MENU`, or `session.end`, whichever the log shows reaches the results screen).
- The code layout, following Teammate Tracker: `native/src/trophy_cabinet.cpp` (Swofty glue), `trophy_logic.hpp` (pure, host-tested), `tests/`, `BUILD_TEST.bat` and `BUILD_RELEASE.bat` copied from Teammate Tracker's pattern with the D:\Swofty fallback.
- `compat.launcher` (at least 1.10.109 for `ui.tile`, raised to what the screen needs) and `requires swofty.core`.
