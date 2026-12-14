# Trophy Cabinet: the cabinet drawn as an overlay (14 Dec 2026)

Amends `2026-12-14-trophy-cabinet-v1-redesign.md`, section 2 (the cabinet screen). Everything else stands.

## Why

PC test 3 (tc9): the stock Settings grid works but looks wrong for a trophy room. Huge, mostly empty tiles; icons
small, grey and tucked in a corner; a wall of red tags. Brad: "This looks awful." The unlock card, drawn with the
overlay, looked right. Brad picked approach A (draw the cabinet ourselves in the card's style) and approved the
mockup (`2026-12-14-cabinet-mockup-wins.png`, `2026-12-14-cabinet-mockup-seasons.png`, drawn by
`tools/screen/mockup.py`): "That's brilliant."

## What it is

- **Opening:** the TROPHY CABINET entry on the main menu still opens a `ui.screen`. That screen is now a bare host:
  the stock Settings frame and background, the stock **Back** prompt, no tiles, its title hidden. While it's open, the
  addon draws the cabinet over it with `swofty/overlay.hpp`.
- **Knowing it's open:** the addon subscribes to `ui.route.open` (`swofty/systems/ui.hpp`, a notify-style `after`
  handler; it never cancels). Our route `open_trophy_cabinet` opens it. Any other route closes it (Back runs the screen's
  `back` route), and so do a session start and a 2 s silence from the frame thread. If the point is unavailable (log
  `[hooks] ui.route.open unavailable`), the host screen shows a stock line saying so, and the cabinet can't open.
- **Input:** read from `overlay::input` without taking focus, so the game keeps every key it would use on a stock
  screen (Back included). Arrows and the d-pad move, LB/RB and Tab/Shift+Tab switch sections, Page Up/Page Down jump.
  Mouse support is not in 1.0.
- **Layout, as the mockup:**
  - a header with TROPHY CABINET, the N / 30 count, the bronze, silver and gold counts and one red progress bar;
  - the sections on the left with counts and mini bars: WINS, PERFECTION, PLACES, MILESTONES, RIVALS, CAREER,
    HALL OF FAME, SEASONS;
  - the selected section's cards in the middle, four across: lit icons with a tier-colour top strip when earned,
    dim when not, and a mini bar on counters. The cards scroll by rows when a section has more than fit (Seasons);
  - the selected trophy on the right: a big icon, the name, the tier, the description, then "UNLOCKED 14 DEC 2026" and
    "Earned at Interlagos" (from the unlock's source), or the progress bar and count;
  - Seasons: laurel cards with the year, RACE WON, CHAMPION or NOT WON YET. Every installed season shows (no slot
    limit). Season details: SEASON CHAMPION or RACE WON.
  - footer hints for MOVE and SECTION, beside the stock Back prompt.
- **Look:** the card's palette (navy `#121620` headers, `#19212E` rows, red `#E10600` accent, `#A5ACBA` sub text),
  the tier colours, the game's Formula1 TV Bold and Display Regular, the addon's own icon PNGs. It scales with the
  screen (1920x1080 design units) and sits inside the 16:9 safe area on wider screens.
- **Preview:** `dev_preview.txt` shows everything unlocked, as before.

## Approaches considered

1. **The stock Settings grid (tc9):** rejected after the PC test (above).
2. **Another stock screen (Customisation badges):** rejected: new reverse-engineering, and still boxed in by a
   stock layout.
3. **The overlay, over a bare host screen (chosen).** The host keeps the stock background and Back. `ui.route.open`
   tells the addon when it's open, with no launcher change.
4. **The overlay over the main menu, opened by cancelling the route:** rejected. The core hides the main menu's panel
   when a route fires, and Back would need the addon to hold focus.
5. **A launcher PR firing `menu.screen`:** not needed (3 works with today's launcher).

## Left to the builder

- The exact sizes; the mockup is the reference.
- Which cards to scroll and when; the selection always stays visible.
- The host screen's file, built by `tools/screen/build_screen.py` from the same ADDON SETTINGS home.
