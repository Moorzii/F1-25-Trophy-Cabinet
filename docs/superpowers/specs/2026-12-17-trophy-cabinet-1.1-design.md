# Trophy Cabinet 1.1: 10 new trophies and a Stats page

## Why

1.0 shipped on 14 Dec 2026 and had about 300 downloads in two days. 1.1 gives players more to chase without turning the cabinet into a chore, and shows them the numbers the addon already records.

## Goals

- 10 new trophies (30 → 40). Every one comes from data the race tracker already reads, so there are no new game hooks.
- A **STATS** section in the cabinet, built from races.csv and laps_led.csv.
- Nobody loses anything they earned in 1.0.

## Non-goals and anti-goals

- No new bindings, hooks or game reads beyond the existing tracker. No online features.
- No season-pack-specific code, names or years. Anything tied to a team or a track uses stock F1 25 team families only, and fails safe (no trophy, no error) for anything else.
- The cabinet must not go dark for existing players: a new trophy that their history already satisfies unlocks on first load.

## The 10 new trophies

| id | Name | Tier | Section | Rule (dev records excluded, as in 1.0) |
|---|---|---|---|---|
| pole_sitter | POLE SITTER | bronze | Wins | Win from P1 on the grid 10 times (counter, 10) |
| unstoppable | UNSTOPPABLE | gold | Wins | Win 5 races in a row (longest_run of wins ≥ 5) |
| storm_chaser | STORM CHASER | silver | Wins | Win 5 wet races (counter, 5) |
| clean_streak | CLEAN STREAK | silver | Perfection | 5 finished races in a row with no warnings or penalties |
| hometown_hero | HOMETOWN HERO | bronze | Places | Win at your team's home race (table below) |
| podium_run | PODIUM RUN | silver | Milestones | 5 podiums in a row |
| comeback_kid | COMEBACK KID | gold | Milestones | Win after being P20 or lower at the end of a lap (lowest_pos ≥ 20) |
| marathon_man | MARATHON MAN | silver | Milestones | Finish a race of 300 km or more (length_km ≥ 300) |
| lone_wolf | LONE WOLF | silver | Rivals | Win while your teammate finishes outside the top 10 or doesn't finish |
| loyalty | LOYALTY | silver | Rivals | Win 20 races with the same team family (counter, 20) |

Totals: gold 9, silver 18, bronze 13 (40). Hall of Fame now means the other 39.

Descriptions on the card and in the cabinet are the Rule column in plain words, like the 1.0 ones.

### Hometown Hero table (stock team families → track keys)

ferrari → monza, imola · mclaren, williams, mercedes, aston_martin, red_bull, alpine (Enstone) → silverstone · racing_bulls → imola · haas, cadillac → austin · audi → no home race in the stock calendar (sauber → none) · any other family → no match (the trophy is just not earnable with that team).
Ruling to confirm in the build: the exact team and track keys come from the game's own keys as logged in races.csv (e.g. red_bull_26, silverstone).

### Lone Wolf needs one new field

RaceRecord version 3 adds `teammate_pos` (0 = unknown or no teammate; 99 = teammate didn't finish). Version 1 and 2 lines still load, with 0. The tracker already keeps `mate_pos_` and its status. Lone Wolf can't unlock from 1.0 history, only from new races.

## Keeping 1.0 progress

- **Retroactive unlocks:** on first load of 1.1, derive() runs over the history as it does now. Anything newly satisfied is written to trophies.csv with source `history` and **no card or popup** (a quiet unlock, so nobody gets ten cards in the menu).
- **Hall of Fame:** once in trophies.csv it stays unlocked even though it now needs 39 others. If its unlock date is before the 1.1 install, the details panel shows "EARNED IN 1.0 (30 TROPHIES)".
- 1.1 never revokes a 1.0 unlock except through the existing final-result correction.

## The STATS section

A ninth section, **STATS**, at the bottom of the left list. It draws a single panel in the grid area instead of cards, in the same style.

- **Totals:** races, wins, podiums, poles (grid P1), laps led, fastest laps, wet wins, distance driven (km).
- **Favourites:** most-raced track, best track (most wins, ties broken by most recent), best team family (most wins).
- **Streaks:** longest winning run, longest podium run, longest finishing run.
- Release records only, as for trophies (dev records are shown only in test builds, marked DEV).
- The details panel on the right shows the selected line's explanation. Navigation is the same: up and down move through lines, and the section keys leave.

Layout (approved mockup, 17 Dec: `docs/superpowers/specs/2026-12-17-stats-mockup-*.png`, `tools/screen/mockup_stats.py`): TOTALS as 8 number tiles (4 x 2, 196 x 96), FAVOURITES as 3 wide rows (832 x 52: label, value, count), BEST STREAKS as 3 tiles (268 x 70). The section list shows "N RACES" for STATS. The details panel shows the value big, the label in red, the explanation and one or two extras (the win rate and latest win for WINS; "Next best" for the favourites). The arrows move like the trophy grid (4 across in TOTALS, 1 in FAVOURITES, 3 in STREAKS, up and down between groups), and clicks select.

A new, empty install shows dashes, not zeros, and the line "Race to start your stats."

## Art and layout

- 20 new icons (lit and dim) drawn by tools/icon/make_icons.py in the 1.0 style, and 20 more ui.texture_slice records (83 in total).
- Wins grows to 10 cards (3 rows), which the existing MORE ABOVE / MORE BELOW scrolling covers.
- No other layout change. Approved 1.0 mockup style throughout.

## Approaches considered

1. **Extend the 1.0 catalogue and derive() (chosen).** It keeps one source of truth, it's host-testable, and the retroactive unlocks come for free.
2. A separate "1.1 pack" file with its own rules engine. It was rejected: it duplicates derive() and splits the Hall of Fame logic.
3. Stats as a separate menu screen. It was rejected: it needs another route and screen, and the cabinet overlay already has the space and the input handling.

## Left to the builder

Exact copy for the stats explanations, icon artwork within the 1.0 style, and the test labels (`-tc<N>`). The release version is 1.1.0, with the swofty.json version bumped and Swofty and OverTake changelogs drafted.
