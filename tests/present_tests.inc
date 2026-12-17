// Task 5: the text the player sees.
#include "present.hpp"

TEST(row_value_forms)
{
    tc::Progress locked{"from_the_back", false, 0, 0, ""};
    tc::Progress counting{"centurion", false, 63, 100, ""};
    tc::Progress done{"centurion", true, 100, 100, ""};
    CHECK(tc::row_value(locked, "") == "LOCKED");
    CHECK(tc::row_value(counting, "") == "63 / 100");
    CHECK(tc::row_value(done, "2026-12-12") == "UNLOCKED - 12 DEC 2026"); // the game font has no U+00B7 (test 4)
    CHECK(tc::row_value(done, "") == "UNLOCKED");
    CHECK(tc::date_text("2026-01-05") == "05 JAN 2026");
    CHECK(tc::date_text("bad") == "");
}


TEST(popup_one_and_many)
{
    std::vector<std::string_view> one{"grand_slam"};
    auto [t1, b1] = tc::popup_text(one);
    CHECK(t1 == "TROPHY UNLOCKED");
    CHECK(b1 == "GRAND SLAM \xE2\x80\x94 Start from P1, win, set the fastest lap and lead every lap.");
    std::vector<std::string_view> three{"maiden_win", "hat_trick", "clean_sheet"};
    auto [t3, b3] = tc::popup_text(three);
    CHECK(t3 == "3 TROPHIES UNLOCKED");
    CHECK(std::count(b3.begin(), b3.end(), '\n') == 2);
    std::vector<std::string_view> unknown{"nope"};
    CHECK(tc::popup_text(unknown).second.empty());
}

TEST(popup_cap)
{
    std::vector<std::string_view> all;
    for (const tc::Trophy &t : tc::kTrophies)
        all.push_back(t.id);
    auto [title, body] = tc::popup_text(all);
    CHECK(title == "40 TROPHIES UNLOCKED");
    CHECK(body.size() <= 4000);
    CHECK(body.back() == '.');
    std::string body2 = tc::popup_body_capped(all, 120); // a tiny cap keeps whole lines only
    CHECK(body2.size() <= 120 && body2.back() == '.' && body2.find("MAIDEN WIN") == 0);
}

TEST(toast_under_200)
{
    for (const tc::Trophy &t : tc::kTrophies)
        CHECK(tc::toast_detail(t.id).size() <= 200 && tc::toast_detail(t.id) == t.name);
    CHECK(std::string_view(tc::kToastTitle) == "TROPHY UNLOCKED");
}

TEST(screen_title_uses_stock_markup)
{
    // the generated settings pages style the second word with {s:17_regular_uber}; the count takes its place
    CHECK(tc::screen_title(14) == "TROPHY CABINET  {s:17_regular_uber}14 / 40{/s}");
}


// Redesign Task 6: the card's text.
TEST(card_texts)
{
    CHECK(std::string(tc::kCardLabel) == "TROPHY UNLOCKED");
    CHECK(tc::card_name("survivor") == "SURVIVOR");
    CHECK(tc::card_line("survivor") == "Finish a race that five or more rivals didn't.");
    CHECK(tc::card_name("nope").empty() && tc::card_line("nope").empty());
}

// Redesign Task 9: the cabinet grid's tiles.
TEST(tile_value_texts)
{
    tc::Progress done{"centurion", true, 100, 100, ""};
    tc::Progress counting{"centurion", false, 63, 100, ""};
    tc::Progress locked{"grand_slam", false, 0, 0, ""};
    CHECK(tc::row_value(done, "2026-12-13") == "UNLOCKED - 13 DEC 2026");
    CHECK(tc::row_value(counting, "") == "63 / 100");
    CHECK(tc::row_value(locked, "") == "LOCKED");
}

TEST(tile_title_tags_progress)
{
    tc::Progress done{"centurion", true, 100, 100, ""};
    tc::Progress counting{"centurion", false, 63, 100, ""};
    tc::Progress none{"centurion", false, 0, 100, ""};
    tc::Progress locked{"grand_slam", false, 0, 0, ""};
    CHECK(tc::tile_title(done) == "CENTURION  {s:18_regular_upper_part_neg}UNLOCKED{/s}");
    CHECK(tc::tile_title(counting) == "CENTURION  {s:18_regular_upper_part_neg}63 / 100{/s}");
    CHECK(tc::tile_title(none) == "CENTURION");
    CHECK(tc::tile_title(locked) == "GRAND SLAM");
}

TEST(tile_icons_lit_or_dim)
{
    CHECK(tc::tile_icon("grand_slam", true) == "#overrides.home_screen.tiles_solo_6x6[tc_grand_slam_lit]");
    CHECK(tc::tile_icon("grand_slam", false) == "#overrides.home_screen.tiles_solo_6x6[tc_grand_slam_dim]");
}

TEST(season_tile_texts)
{
    tc::SeasonTile none{2008, false, false}, won{2012, true, false}, champ{2017, true, true};
    CHECK(tc::season_title(none) == "2008");
    CHECK(tc::season_title(champ) == "2017  {s:18_regular_upper_part_neg}CHAMPION{/s}");
    CHECK(tc::season_title(won) == "2012  {s:18_regular_upper_part_neg}WON{/s}");
    CHECK(tc::season_value(none) == "NOT WON YET");
    CHECK(tc::season_value(won) == "RACE WON");
    CHECK(tc::season_value(champ) == "DRIVERS' CHAMPION");
    CHECK(tc::season_icon(none) == "#overrides.home_screen.tiles_solo_6x6[tc_season_dim]");
    CHECK(tc::season_icon(won) == "#overrides.home_screen.tiles_solo_6x6[tc_season_lit]");
    CHECK(tc::season_icon(champ) == "#overrides.home_screen.tiles_solo_6x6[tc_season_gold]");
}

TEST(season_header_counts_won_of_total)
{
    tc::SeasonSlots s;
    s.won = 6;
    s.total = 19;
    CHECK(tc::seasons_header(s) == "SEASONS  {s:17_regular_uber}6 / 19 WON{/s}");
    s.total = 27;
    s.more = 3;
    CHECK(tc::seasons_header(s) == "SEASONS  {s:17_regular_uber}6 / 27 WON, 24 SHOWN{/s}");
    tc::SeasonSlots empty;
    CHECK(tc::seasons_header(empty) == "SEASONS");
}
