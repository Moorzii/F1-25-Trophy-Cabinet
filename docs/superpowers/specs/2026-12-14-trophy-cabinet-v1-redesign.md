# Trophy Cabinet: redesign before 1.0 (14 Dec 2026)

Amends `2026-12-13-trophy-cabinet-design.md`. Everything there still holds unless this document says otherwise: the counting rules, fairness, storage, settings, logging, edge cases, and the rules about online play, season packs and code that only reads.

## Why

Brad saw the first full build on 14 Dec (tile, list screen, popup) and called it "underwhelming and undercooked". It works, but:

- the screen is a settings list;
- locked and unlocked trophies look almost the same;
- nothing marks the moment you earn a trophy;
- the trophies don't reach across F1 history.

He asked for:

- a card that swipes in after you cross the line, like Teammate Tracker's, firing only once the result is final;
- a better trophy screen, with icons;
- trophies for the different eras ("win a race in the 2008 season").

He handed every other decision to Claude.

Success: the screen reads as a trophy room and the moment you earn one feels like an event. Both still look stock in every screenshot (the Teammate Tracker delisting lesson).

## What changes

### 1. The unlock card (new)

A card drawn in a `hud.slot` with `swofty/overlay.hpp`. That's the route Swofty confirmed counts as the OSD system, the same one Teammate Tracker and Race Engineer Popup use. Players can move it with the launcher's HUD Editor.

- **When:** after the chequered flag, once the race result is final. Final means every racer's result status is 3–7 (finished, DNF, DSQ, NC, retired), and the player's position and status haven't changed for 2 s. That is Teammate Tracker's recap signal, tightened to cover the whole field. At that moment the race settles: the record is written and the unlocks are worked out.
- **If the field isn't classified while the celebration is still on screen** (the player skips it, or it ends first), the card isn't shown. Its unlocks go into the results popup, which fires once the game is back in the menus (the same path as today). A card never draws in a menu. *(Claude's call: the gate stays strict, because firing on a provisional result is the one thing Brad ruled out.)*
- **Restart after the race has settled:** the race stays counted, because it finished and was classified. A restart before it settles throws the attempt away, as before. *(Claude's call.)*
- **Correction:** `session.end` reads the result again. If it differs, the record is corrected, the trophies are worked out again, and any unlock that no longer holds is removed from `trophies.csv`, with a log line. A card that was already shown can't be taken back, but the cabinet stays truthful. That's rare: the game applies penalties before the field is classified. *(Claude's call, from the "never award wrongly" anti-goal.)*
- **What it shows:** a small `TROPHY UNLOCKED` label, the trophy's icon, its name and its one-line description. Several unlocks queue, one card each, 4.5 s apiece. The card swipes in from the right over 250 ms (ease-out) and swipes back out.
- **Where:** a default slot in the lower right of the screen, clear of the celebration's own titles.
- **Look:** the style of Teammate Tracker 2.0's Native card. Its fonts come from the game's `ui_package`: Formula1 TV bold for the name and Formula1 display regular for the rest. Panel colours, red accent bar and corner treatment follow that card. Card code (drawing, fonts, the swipe easing) is reused from Teammate Tracker 2.0.1.
- **Draws through the celebration cutscene:** the cutscene bit is allowed (Teammate Tracker's `hud_ok_for` rule). The card never draws in menus or replays.
- **Fallback:** if the overlay is unavailable, or the session unloads before the card is shown, the unlocks go into the existing results popup.
- Leader of the Pack (an unlock mid-race) keeps its race HUD toast. Career titles keep the popup (they're decided in the menus).

### 2. The cabinet screen: an icon grid

Approach A (chosen): a new screen in `flow_options` with:

- a grid of trophy tiles, grouped into sections;
- a side panel showing the focused trophy's large icon, name, description and status ("UNLOCKED - 13 DEC 2026", "63 / 100", "LOCKED");
- the title badge "TROPHY CABINET 14 / 30".

Each tile shows its icon:

- **Unlocked:** lit: a white glyph inside a ring in its tier colour, on the game's dark tile.
- **Locked:** a dim version.
- **Counters:** a thin progress bar if the grid allows it; otherwise the side panel shows the progress.

Sections, in order: WINS, PERFECTION, PLACES, MILESTONES, RIVALS, CAREER, SEASONS, HALL OF FAME.

- **Season tiles on a screen that is built once:** the screen has 24 SEASONS slots. A slot with no season behind it is hidden (its `_shown` leaf is false). The installed seasons fill the slots newest first. If more than 24 are installed, the rest still count towards Time Traveller, the log names them, and the section's footer row says "+N more". Each slot uses one generic season icon in three states (dim, lit, gold), with its year in a text leaf. No art is drawn for a specific year. *(Claude's call.)*
- **Title badge:** it counts the 30 fixed trophies ("14 / 30"). The SEASONS header carries its own count ("SEASONS  6 / 19 WON"). *(Claude's call.)*
- **Built like the current screen:** copied from a stock screen that already lays out image tiles. A Python build script, checked with the launcher's `check::screens` and `check::ui_edit` (0 hard findings). Data from `view_model_data.hud_tc_*` leaves.
- **Icons:** images added as `ui.texture_slice` records in `home_screen.tiles_solo_6x6`, the one core-grown array meant for tile art. Each trophy gets a lit and a dim slice. The tier tint (bronze, silver or gold) is baked into the lit slice, with white for the glyph and the tier colour for the ring, so no tint binding is needed. The season icon has three slices. That makes 30×2 + 3 = 63 slices. *(Claude's call.)*
- **Spike first (throwaway, before the plan's real screen task):** on Brad's PC, prove two things:
  1. a copied stock grid screen renders our tiles;
  2. a tile's image can switch between two slices from a native leaf, or two stacked images can switch with a bool leaf.

  If either fails, the screen is **approach B**: today's list screen with an icon per row, section header rows, dimmed locked rows, and the same large-icon side panel.
- The tile route and Back already work (launcher 1.11.14, PR #2023).

### 3. Season trophies (new, dynamic)

A SEASONS section with one tile per season the player has installed, labelled with the season's year ("2008").

- A tile lights when you win a race in that season. It turns gold when you also win that season's drivers' title in a career.
- **The season list** is built from what the game loads:
  - career season years seen;
  - the year of each Grand Prix season box;
  - the stock game's own season.
  No pack names or ids appear in the code or the text.
- **Grand Prix season year (no launcher PR needed):** the builder check found that the launcher already exposes it.
  - **An addon season box:** the context's `content().id` names the package. `content::packages.get(id)->season` is its year. These are typed registry reads, and the core does the same when a box activates.
  - **A stock box:** it has no package. The stock 2026 box runs under the game's own `f1_26` setup mode, and every other stock box is the game's own season (2025). This reads the session's setup mode with a `setup_mode("f1_26")`-scoped `session.start` handler. Both names are the base game's own, not a pack's.
  - **Careers:** they use `career()->year`, as today.
  - **Unknown:** if none of these gives a year, the race counts for everything except season tiles, and the log says why.
- Season tiles don't count towards Hall of Fame: players have different seasons installed.
- Time Traveller (win in five different seasons) stays and reads the same season identity.

### 4. The trophy list: 25 becomes 30

Five new fixed trophies, each detectable from data the tracker already reads:

| Trophy | Condition |
|---|---|
| HALF CENTURY | win 50 races (completes the 1, 10, 50 set with Maiden Win and Double Digits) |
| LAST-LAP HERO | win after being P2 or lower at the end of the second-to-last lap (from the lap samples) |
| SURVIVOR | finish a race in which at least five other cars didn't (from every racer's final status) |
| ROOKIE SENSATION | win a race in the first season of a career |
| BACK TO BACK | win the drivers' title in two seasons in a row of the same career |

Hall of Fame becomes "unlock every other fixed trophy" (29). The catalogue gets a `tier` (bronze, silver or gold) used only to tint the tile's icon: everyday, hard, legendary.

### 5. Kept as they are

The 25 trophies' rules, the storage (`races.csv` gains `others_out` for Survivor and `p_penultimate` for Last-Lap Hero, written as version 2 lines; version 1 lines still load), the dev switches, the logging, the 25% rule and the multiplayer witnesses.

## Approaches considered

1. **Screen: an icon grid (chosen)**, with a spike to remove the risk.
2. **Screen: the list, upgraded (fallback).**
3. **Screen: an overlay-drawn cabinet: rejected.** The Addon Browser rules allow overlays only in the race HUD.
4. **Unlock moment: the card at the line: rejected.** The result is provisional at the line.
5. **Unlock moment: the card on final result: chosen.**
6. **Grand Prix season year:**
   - the content registry plus the setup mode (already in the launcher): chosen after the builder check;
   - a new launcher API, `era::selected()`: dropped, because it isn't needed;
   - working out the year from the content id's text: rejected, because it's pack names by the back door;
   - Instant Race's memory offsets: rejected, because they're not bindings-only.

## Testing (designed for very little time on Brad's PC)

- Host tests for:
  - the final-result gate (all classified, stable for 2 s, restart, quit, correction at `session.end`);
  - the card queue;
  - the new trophies;
  - season derivation;
  - version 1 and 2 record lines.
- Every screen build passes the launcher's checks here.
- The card's layout is checked here: render its geometry to a PNG with the same code paths (as done for Teammate Tracker's restyle).
- On the PC:
  1. the spike (2 minutes);
  2. one won 1-lap race with a dev switch, to see the card;
  3. the screen with `dev_preview.txt`;
  4. one Grand Prix race on a non-stock season box, if one is installed, to check the season line in the log.

## Left to the builder

- Which stock grid screen to copy.
- How tiles bind (an image string or stacked bool images).
- Icon drawing (cairo, 256 px, flat white glyphs matching F1 25's menu icons) and the dim variant.
- The 24-slot cap, if the grid's page size suggests a better number.
- The card's exact geometry and colours, taken from Teammate Tracker 2.0's Native card.
- The default slot rect.
- The era PR's API shape, following `swofty/era.hpp`'s existing style.
