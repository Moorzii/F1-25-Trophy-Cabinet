# Trophy Cabinet 1.2: TRACKS, NEXT UP and two fixes

Brad (28 Dec 2026): downloads have slowed and no bugs have been reported, so 1.2 should be an update players notice. He approved the mockups (`2026-12-28-mockup-tracks.png`, `2026-12-28-mockup-next-up.png`, made by `tools/screen/mockup_tracks.py`) with "do whatever you feel is good".

## 1. TRACKS section (the Track Diary)
- A tenth section, between SEASONS and STATS. To fit, the section list rows become 64 high on a 72 step, so the last row ends at 236 + 9×72 + 64 = 948.
- One tile per circuit raced, from counted release races (dev races in a test build with a switch on, marked "(DEV)" as STATS is). Sort: most races, then most recent.
  - The tile (196 × 172, 4 across, 3 rows visible, scrolling as the trophy grids do) shows the track name, its wins (big) and "N RACES   BEST Pn" ("BEST DNF" when never finished).
  - The top strip is gold if you've won there, white for a podium, grey for neither.
- The details panel shows the name, a tag (YOUR BEST TRACK for the stats' best track, MOST RACED, or nothing), and then:
  - Rows for RACES, WINS, PODIUMS, BEST FINISH, POLES and FASTEST LAPS. Laps led is left out: it isn't stored per track.
  - LAST TIME: "P1 from P8 in the wet, 17 DEC 2026", or "DNF from P8, …".
  - EARNED HERE: up to 3 trophy names from unlocks whose source is `race:<date>:<track>`, then "+N more".
- The section list shows "N TRACKS". The summary is "N RACED, M WON AT". With no races it shows "NO RACES YET", and the panel says "Race to start your track diary."

## 2. NEXT UP card
- After a counted race whose final result unlocks nothing, and if the new setting `next_up_card` (toggle, default on, "Next up card") is on, one card goes into the existing queue for the counter trophy closest to done.
- Closest means the highest count/target among trophies with target > 0, not unlocked and count ≥ 1. A tie goes to the fewest remaining, then catalogue order. If there's none, there's no card.
- The card uses the trophy card's frame and slot: header "NEXT UP", right-aligned "N TO GO", the trophy's dim icon and name, a progress bar in its tier colour, and "count / target".
- It never goes to the popup. When the queue drains to the popup, it's dropped.

## 3. Fixes from the 1.1 review (deferred minors)
- **Hall of Fame counts kept unlocks:** it's due when every other trophy is either derived or kept in trophies.csv (non-dev for a release unlock). The glue's rederive unlocks it then.
- **The "EARNED IN 1.0 (30 TROPHIES)" marker:** shown only when the kept Hall of Fame is dated before 2026-12-17.

## Not in 1.2
Wheel buttons; laps led per track.

Release: 1.2.0, with test builds labelled `v1.2.0-tc<N>`.
