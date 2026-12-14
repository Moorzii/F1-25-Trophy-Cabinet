# Cabinet Overlay Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Replace the stock-grid cabinet with the approved overlay-drawn cabinet over a bare host screen.

**Architecture:** A pure model (`cabinet_model.hpp`: sections, cards, details text, navigation) built on the frame
thread and copied to the paint thread; a drawing header (`cabinet_draw.hpp`) rendered with `swofty/overlay.hpp` and
checked on the host with the cairo stand-in; a bare host `ui.screen`; `ui.route.open` says when it is open.

**Spec:** `docs/superpowers/specs/2026-12-14-cabinet-overlay-design.md` (amends the redesign spec).

## Global Constraints

- Swofty libraries only; no hooks of our own; the route handler never cancels a route.
- No focus taken: the game keeps Back.
- Look as the approved mockup (`docs/superpowers/specs/2026-12-14-cabinet-mockup-*.png`).
- Version tag `v1.0.0-tc10` and up.

## Review Focus

1. A route other than ours (Back, or one from another addon) closes the cabinet; it never stays drawn over another screen. Test: `cabinet_closes_on_any_other_route`.
2. Seasons with more cards than fit: the selection always stays visible while scrolling. Test: `nav_scrolls_to_keep_selection_visible`.
3. Moving off the end of a short last row lands on the row's last card. Test: `nav_down_into_short_row_lands_on_last`.
4. An unlock with no race source (career, history) shows no "Earned at" line. Test: `earned_at_only_for_races`.
5. Zero installed seasons (no packages read): the SEASONS section still shows the base game's year. Test: `seasons_section_never_empty`.

### Task 1: The model and navigation (`native/src/cabinet_model.hpp`, `tests/cabinet_tests.inc`)

Produces `tc::Cabinet build_cabinet(const std::array<Progress,30>&, std::span<const Unlock>, std::span<const SeasonTile>, bool preview)`,
`struct CabCard`, `struct CabSection`, `struct Cabinet` (counts per tier, sections in spec order),
`class CabNav { void section(int d); void move(int dx, int dy); int section_index, card, top_row; }` with 4 columns
and a visible-rows count, `class CabinetOpen { void route(std::string_view r); void session_start(); bool open() const; }`,
and `std::string earned_at(std::string_view source)`. Tests first, then code; `sh tests/run.sh` green.

### Task 2: Drawing (`native/src/cabinet_draw.hpp`, `tools/card/render_cabinet.cpp`)

`void draw_cabinet(ov::Paint*, float sw, float sh, const Cabinet&, const CabNav&, const CardRes&)`, in the mockup's
design units scaled to the screen's 16:9 area. Rendered on the host with the cairo stand-in onto the menu screenshot;
compared with the mockup by eye.

### Task 3: The host screen and the glue (`tools/screen/build_screen.py`, `ui/trophy_cabinet.ui`, `trophy_cabinet.cpp`)

Host screen: the ADDON SETTINGS home with no rows, no title, Back kept. Glue: subscribe `ui.route.open` (after),
load all icons once, build the Cabinet on the frame thread when dirty, copy it to the paint thread, read input in
paint, draw while open and not in a session. Checks: uicheck, tc_screen, zig build. PC test with tc10.

### Task 4: Docs

README (the cabinet), ROADMAP (test notes), drafts screenshots.
