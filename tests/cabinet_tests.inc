// Cabinet overlay Task 1: the model, the details text and the navigation.
#include "cabinet_model.hpp"

namespace cab {
inline std::array<tc::Progress, tc::kTrophyCount> board(std::initializer_list<std::string_view> unlocked)
{
    std::array<tc::Progress, tc::kTrophyCount> b{};
    for (size_t i = 0; i < tc::kTrophyCount; i++) {
        b[i].id = tc::kTrophies[i].id;
        b[i].target = tc::kTrophies[i].target;
        for (std::string_view u : unlocked)
            b[i].unlocked |= u == b[i].id;
    }
    return b;
}
inline const tc::CabCard *find(const tc::Cabinet &c, std::string_view id)
{
    for (const auto &s : c.sections)
        for (const auto &k : s.cards)
            if (k.id == id)
                return &k;
    return nullptr;
}
} // namespace cab

TEST(cabinet_sections_in_spec_order_with_counts)
{
    auto b = cab::board({"maiden_win", "hat_trick", "grand_slam"});
    std::vector<tc::Unlock> u{{"maiden_win", "2026-12-13", "race:2026-12-13:melbourne", false}};
    std::vector<tc::SeasonTile> seasons{{2026, true, false}, {2025, true, true}, {2024, false, false}};
    tc::Cabinet c = tc::build_cabinet(b, u, seasons, false);
    const char *names[] = {"WINS", "PERFECTION", "PLACES", "MILESTONES", "RIVALS", "CAREER", "HALL OF FAME", "SEASONS"};
    CHECK(c.sections.size() == 8);
    for (size_t i = 0; i < c.sections.size() && i < 8; i++)
        CHECK(c.sections[i].name == names[i]);
    CHECK(c.unlocked == 3 && c.total == 40);
    CHECK(c.sections[0].got == 2 && c.sections[0].total == 10 && c.sections[0].summary == "2 OF 10 UNLOCKED");
    CHECK(c.tier_got[int(tc::Tier::gold)] == 1 && c.tier_total[int(tc::Tier::gold)] == 9);
    CHECK(c.sections[7].got == 2 && c.sections[7].total == 3 && c.sections[7].summary == "2 OF 3 WON, 1 TITLE");
}

TEST(cabinet_card_texts)
{
    auto b = cab::board({"maiden_win"});
    b[1].count = 4; // double_digits 4 / 10
    std::vector<tc::Unlock> u{{"maiden_win", "2026-12-13", "race:2026-12-13:interlagos", false}};
    tc::Cabinet c = tc::build_cabinet(b, u, {}, false);
    const tc::CabCard *mw = cab::find(c, "maiden_win");
    CHECK(mw && mw->lit && mw->status == "13 DEC 2026" && mw->icon == "tc_maiden_win_lit" && mw->frac < 0);
    CHECK(mw && mw->tier_label == "BRONZE TROPHY" && mw->line1 == "UNLOCKED 13 DEC 2026" &&
          mw->line2 == "Earned at Interlagos");
    const tc::CabCard *dd = cab::find(c, "double_digits");
    CHECK(dd && !dd->lit && dd->status == "4 / 10" && dd->icon == "tc_double_digits_dim");
    CHECK(dd && dd->frac > 0.39f && dd->frac < 0.41f && dd->line1 == "4 / 10" && dd->line2.empty());
    const tc::CabCard *gs = cab::find(c, "grand_slam");
    CHECK(gs && gs->status == "LOCKED" && gs->frac < 0 && gs->line1 == "LOCKED");
}

TEST(earned_at_only_for_races)
{
    CHECK(tc::earned_at("race:2026-12-13:interlagos") == "Earned at Interlagos");
    CHECK(tc::earned_at("race:2026-12-13:silverstone_reverse") == "Earned at Silverstone Reverse");
    CHECK(tc::earned_at("career").empty());
    CHECK(tc::earned_at("history").empty());
    CHECK(tc::earned_at("race:2026-12-13:").empty());
}

TEST(cabinet_season_cards)
{
    std::vector<tc::SeasonTile> seasons{{2025, true, true}, {2021, true, false}, {2019, false, false}};
    tc::Cabinet c = tc::build_cabinet(cab::board({}), {}, seasons, false);
    const tc::CabSection &s = c.sections.back();
    CHECK(s.cards.size() == 3);
    if (s.cards.size() == 3) {
        CHECK(s.cards[0].name == "2025" && s.cards[0].status == "CHAMPION" && s.cards[0].icon == "tc_season_gold" &&
              s.cards[0].tier == tc::Tier::gold && s.cards[0].tier_label == "SEASON CHAMPION");
        CHECK(s.cards[1].status == "RACE WON" && s.cards[1].icon == "tc_season_lit" && s.cards[1].lit);
        CHECK(s.cards[2].status == "NOT WON YET" && s.cards[2].icon == "tc_season_dim" && !s.cards[2].lit &&
              s.cards[2].tier_label == "SEASON");
    }
}

TEST(seasons_section_never_empty)
{
    tc::Cabinet c = tc::build_cabinet(cab::board({}), {}, {}, false);
    CHECK(c.sections.back().name == "SEASONS" && c.sections.back().total == 0 &&
          c.sections.back().summary == "NO SEASONS FOUND");
}

TEST(cabinet_preview_unlocks_everything)
{
    tc::Cabinet c = tc::build_cabinet(cab::board({}), {}, {}, true);
    CHECK(c.unlocked == 40);
    const tc::CabCard *hof = cab::find(c, "hall_of_fame");
    CHECK(hof && hof->lit);
}

TEST(nav_moves_within_and_across_rows)
{
    tc::CabNav n;
    n.move(1, 0, 7, 2);
    CHECK(n.card == 1);
    n.move(0, 1, 7, 2);
    CHECK(n.card == 5);
    n.move(1, 0, 7, 2);
    n.move(1, 0, 7, 2);
    CHECK(n.card == 6); // clamped at the last card
    n.move(0, -1, 7, 2);
    CHECK(n.card == 2);
    n.move(-1, 0, 7, 2);
    n.move(-1, 0, 7, 2);
    n.move(-1, 0, 7, 2);
    CHECK(n.card == 0); // stops at the row's start
}

TEST(nav_down_into_short_row_lands_on_last)
{
    tc::CabNav n;
    n.move(3, 0, 6, 2); // card 3, the first row's last
    n.move(0, 1, 6, 2); // row 2 holds 4 and 5
    CHECK(n.card == 5);
    n.move(0, 1, 6, 2); // no row below
    CHECK(n.card == 5);
}

TEST(nav_scrolls_to_keep_selection_visible)
{
    tc::CabNav n;
    for (int i = 0; i < 4; i++)
        n.move(0, 1, 19, 3); // rows 0..4; three visible
    CHECK(n.card == 16 && n.top_row == 2);
    n.move(0, -1, 19, 3);
    n.move(0, -1, 19, 3);
    n.move(0, -1, 19, 3);
    CHECK(n.card == 4 && n.top_row == 1);
}

TEST(nav_switches_sections_and_wraps)
{
    tc::CabNav n;
    n.move(2, 1, 7, 2);
    n.section(1, 8);
    CHECK(n.section_index == 1 && n.card == 0 && n.top_row == 0);
    n.section(-1, 8);
    n.section(-1, 8);
    CHECK(n.section_index == 7);
    n.section(1, 8);
    CHECK(n.section_index == 0);
}

TEST(cabinet_closes_on_any_other_route)
{
    tc::CabinetOpen o;
    CHECK(!o.open());
    o.route("open_trophy_cabinet");
    CHECK(o.open());
    o.route("back");
    CHECK(!o.open());
    o.route("open_trophy_cabinet");
    o.route("some_other_addon_route");
    CHECK(!o.open());
    o.route("open_trophy_cabinet");
    o.session_start();
    CHECK(!o.open());
}

// tc10 PC test: opening runs fe_home's "close" sub-route right after ours; that must not close the cabinet.
TEST(cabinet_stays_open_through_its_own_sub_routes)
{
    tc::CabinetOpen o;
    o.route("open_trophy_cabinet");
    o.route("close");         // fe_home closes
    o.route("open");          // our screen opens
    o.route("open_no_input");
    CHECK(o.open());
    o.route("back");
    CHECK(!o.open());
}

// tc12 PC test: keyboard without focus (key down states, our own repeat) and mouse clicks.
TEST(key_repeat_fires_on_press_then_repeats)
{
    tc::KeyRepeat r;
    CHECK(r.step(true, 0.0));    // pressed
    CHECK(!r.step(true, 0.3));   // held, before the 0.4 s delay
    CHECK(r.step(true, 0.41));   // first repeat
    CHECK(!r.step(true, 0.45));
    CHECK(r.step(true, 0.51));   // then every 90 ms
    CHECK(!r.step(false, 0.6));  // released
    CHECK(r.step(true, 0.7));    // pressed again
}

TEST(cabinet_hit_test_sections_cards_and_scroll)
{
    std::vector<tc::SeasonTile> seasons;
    for (int y = 2026; y >= 2008; y--)
        seasons.push_back({y, false, false});
    tc::Cabinet c = tc::build_cabinet(cab::board({}), {}, seasons, false);
    tc::CabNav n;
    // 1920x1080: the design units are pixels
    auto h = tc::cabinet_hit(1920, 1080, c, n, 200, 260); // the WINS row
    CHECK(h.kind == tc::CabHit::section && h.index == 0);
    h = tc::cabinet_hit(1920, 1080, c, n, 200, 820); // the SEASONS row
    CHECK(h.kind == tc::CabHit::section && h.index == 7);
    h = tc::cabinet_hit(1920, 1080, c, n, 470 + 212 + 50, 292 + 100); // second card of WINS
    CHECK(h.kind == tc::CabHit::card && h.index == 1);
    h = tc::cabinet_hit(1920, 1080, c, n, 1000, 1000); // nothing there
    CHECK(h.kind == tc::CabHit::none);
    n.section(-1, 8); // SEASONS: 19 cards, 3 rows visible
    h = tc::cabinet_hit(1920, 1080, c, n, 890, 900); // MORE BELOW
    CHECK(h.kind == tc::CabHit::scroll && h.index == 1);
    h = tc::cabinet_hit(1920, 1080, c, n, 470 + 50, 292 + 196 + 50); // row 1, column 0 -> card 4
    CHECK(h.kind == tc::CabHit::card && h.index == 4);
    // on a 2560x1080 ultrawide the 16:9 area is centred: x offset (2560 - 1920) / 2
    h = tc::cabinet_hit(2560, 1080, c, n, 320 + 200, 260);
    CHECK(h.kind == tc::CabHit::section && h.index == 0);
}

// 1.1 Task 3: a stored (release) unlock keeps a trophy lit; Hall of Fame from 1.0
TEST(stored_unlock_keeps_card_lit)
{
    std::vector<tc::Unlock> u{{"world_champion", "2026-12-15", "career", false}};
    tc::Cabinet c = tc::build_cabinet(cab::board({}), u, {}, false);
    const tc::CabCard *k = cab::find(c, "world_champion");
    CHECK(k && k->lit && k->icon == "tc_world_champion_lit");
    CHECK(c.unlocked == 1 && c.tier_got[int(tc::Tier::gold)] == 1);
}

TEST(hall_of_fame_from_1_0_shows_marker)
{
    std::vector<tc::Unlock> u{{"hall_of_fame", "2026-12-15", "race:2026-12-15:monza", false}};
    tc::Cabinet c = tc::build_cabinet(cab::board({"maiden_win"}), u, {}, false);
    const tc::CabCard *k = cab::find(c, "hall_of_fame");
    CHECK(k && k->lit && k->line2 == "EARNED IN 1.0 (30 TROPHIES)");
    auto all = cab::board({});
    for (auto &p : all)
        p.unlocked = true;
    tc::Cabinet full = tc::build_cabinet(all, u, {}, false);
    const tc::CabCard *f = cab::find(full, "hall_of_fame");
    CHECK(f && f->line2 == "Earned at Monza");
}

TEST(dev_unlock_does_not_light)
{
    std::vector<tc::Unlock> u{{"world_champion", "2026-12-15", "career", true}};
    tc::Cabinet c = tc::build_cabinet(cab::board({}), u, {}, false);
    const tc::CabCard *k = cab::find(c, "world_champion");
    CHECK(k && !k->lit && c.unlocked == 0);
}

// 1.1 Task 5: the STATS section
namespace cab {
inline tc::Cabinet with_stats(int races)
{
    std::vector<tc::RaceRecord> rs;
    for (int i = 0; i < races; i++) {
        tc::RaceRecord r;
        r.date = "2026-12-14";
        r.track = "monza";
        r.team = "ferrari_26";
        r.finish_pos = 1 + i % 4;
        r.grid = 2;
        r.laps = 10;
        r.length_km = 100;
        rs.push_back(r);
    }
    auto groups = tc::build_stats(rs, {}, false);
    return tc::build_cabinet(board({}), {}, {}, false, groups, races);
}
} // namespace cab

TEST(stats_section_is_last_and_navigates_lines)
{
    tc::Cabinet c = cab::with_stats(5);
    CHECK(c.sections.size() == 9);
    const tc::CabSection &s = c.sections.back();
    CHECK(s.name == "STATS" && s.stats && s.list_text == "5 RACES" && s.summary == "FROM 5 RACES");
    CHECK(tc::stat_count(s) == 14);
    tc::CabNav n;
    n.section_index = 8;
    n.move_stats(s, 0, 1);
    CHECK(n.card == 4);
    n.move_stats(s, 0, 1);
    CHECK(n.card == 8); // into FAVOURITES
    n.move_stats(s, 0, 1);
    CHECK(n.card == 9);
    n.move_stats(s, 1, 0);
    CHECK(n.card == 9); // one across
    n.move_stats(s, 0, 1);
    n.move_stats(s, 0, 1);
    CHECK(n.card == 12); // the middle streak, under the wide row
    n.move_stats(s, 1, 0);
    CHECK(n.card == 13);
    n.move_stats(s, 0, -1);
    CHECK(n.card == 10);
    n.card = 0;
    n.move_stats(s, -1, 0);
    CHECK(n.card == 0);
    n.move_stats(s, 1, 0);
    n.move_stats(s, 1, 0);
    n.move_stats(s, 1, 0);
    n.move_stats(s, 1, 0);
    CHECK(n.card == 3);
}

TEST(stats_click_selects_line)
{
    tc::Cabinet c = cab::with_stats(3);
    tc::CabNav n;
    n.section_index = 8;
    auto items = tc::cabl::stat_layout(c.sections.back());
    CHECK(items.rects.size() == 14 && items.heads.size() == 3);
    auto r = items.rects[9]; // BEST TRACK
    tc::CabHit h = tc::cabinet_hit(1920, 1080, c, n, r.x + 10, r.y + 10);
    CHECK(h.kind == tc::CabHit::card && h.index == 9);
    CHECK(tc::cabinet_hit(3840, 2160, c, n, (r.x + 10) * 2, (r.y + 10) * 2).index == 9);
}

TEST(stats_empty_panel_message)
{
    tc::Cabinet c = cab::with_stats(0);
    const tc::CabSection &s = c.sections.back();
    CHECK(s.list_text == "0 RACES" && s.summary == "NO RACES YET" && s.empty_note == "Race to start your stats.");
    tc::Cabinet none = tc::build_cabinet(cab::board({}), {}, {}, false);
    CHECK(none.sections.size() == 8);
}
