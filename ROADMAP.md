# Trophy Cabinet roadmap

## Status

- 13 Dec 2026: design and plan agreed (`docs/superpowers/specs/2026-12-13-trophy-cabinet-design.md`, `docs/superpowers/plans/2026-12-13-trophy-cabinet.md`). Building v1.0.0.

## Launcher updates checked

- **13 Dec: up to 1.11.9** (upstream main). 1.11.0 added F1 25 Multiplayer (LAN rooms up to 24) and Co-op careers; nothing else touches live data, toasts, popups, storage or screens since the docs were read. swofty.core 0.2.15.

## Findings

- **Season of a Grand Prix (Time Traveller).** The `year` selector only matches in careers (`native/src/core/hooks/context.hpp`: `Op::year` reads `career->year`). There is no Grand Prix year. But every typed event carries a `swofty::events::Context` whose `content().id` is the active content package (the season box the game loaded, such as a classic season, through `apply/moments.cpp`). That's an addon-callable source with no raw offsets, so Time Traveller counts Grand Prix seasons too. The season key is `y<year>` in a career, else the content id, else `stock` (the game's own season).
- **Multiplayer witnesses.** `Context::room()` is set while this game is in a Swofty multiplayer room (role host/joiner), and `Context::mode()` names `split_screen` and `online_career`. Both are documented and stronger than flow-state names, so they're used as witnesses alongside the AI-driving flag and the flow-name list (spec), which is kept and checked in test 2.
- **Where the Context comes from.** `session.lap` (`swofty/systems/sessions.hpp`, fired from the game's ERS lap site, no UDP needed) passes a Context on every crossing; the first one in a session is captured. `session.start_lights` needs UDP output, so it isn't used.
- **Compiling here.** `pip install ziglang` gives zig 0.17.1 with libc++, so the real DLL (with `record.hpp`, which typed events need) builds in the cloud: about 2.5 minutes cold. `tests/syntax.sh` uses it.

## Next up

- v1.0.0 build (plan tasks 2–12).

## Ideas for later

- 1.x: a badge grid screen with icons, modelled on Customisation → Badges.
