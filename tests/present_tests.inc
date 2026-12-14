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

TEST(header_and_tile)
{
    CHECK(tc::header(14) == "TROPHY CABINET \xC2\xB7 14 / 25");
    CHECK(tc::tile_description(14) == "14 of 25 trophies");
    CHECK(tc::tile_description(1) == "1 of 25 trophies");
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
    CHECK(title == "30 TROPHIES UNLOCKED");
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
    CHECK(tc::screen_title(14) == "TROPHY CABINET  {s:17_regular_uber}14 / 25{/s}");
}

TEST(about_text_forms)
{
    CHECK(tc::about_text(0, "", "") == "0 of 25 trophies unlocked.\nWin races in Grand Prix, Career, My Team and Instant Race to fill the cabinet.");
    CHECK(tc::about_text(3, "grand_slam", "2026-12-12") ==
          "3 of 25 trophies unlocked.\nLatest: GRAND SLAM, 12 DEC 2026.");
    CHECK(tc::about_text(3, "nope", "2026-12-12") == "3 of 25 trophies unlocked.");
}

// Redesign Task 6: the card's text.
TEST(card_texts)
{
    CHECK(std::string(tc::kCardLabel) == "TROPHY UNLOCKED");
    CHECK(tc::card_name("survivor") == "SURVIVOR");
    CHECK(tc::card_line("survivor") == "Finish a race that five or more rivals didn't.");
    CHECK(tc::card_name("nope").empty() && tc::card_line("nope").empty());
}
