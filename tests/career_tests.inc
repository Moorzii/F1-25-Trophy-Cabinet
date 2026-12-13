// Task 5: career titles and the career files.
#include "career_logic.hpp"

namespace car {

inline tc::TitleCheck champion(bool my_team = false)
{
    tc::TitleCheck c;
    c.complete = true;
    c.player_p1_drivers = true;
    c.player_p1_constructors = false;
    c.player_team = 70;
    c.rounds = 24;
    c.season_index = 0;
    c.my_team = my_team;
    return c;
}

inline tc::SeasonStart start_with_player_at(size_t index)
{
    tc::SeasonStart s;
    s.season_index = 0;
    for (uint32_t i = 0; i < 10; i++)
        s.team_order.push_back(i == index ? 70 : 100 + i);
    return s;
}

inline bool has(const std::vector<std::string> &v, std::string_view id)
{
    return std::find(v.begin(), v.end(), id) != v.end();
}

} // namespace car

TEST(title_needs_half_the_rounds)
{
    std::string why;
    auto none = tc::titles_earned(car::champion(), std::nullopt, 11, &why);
    CHECK(none.empty());
    CHECK(why.find("counted 11 of 24 rounds, needs 12") != std::string::npos);
    auto one = tc::titles_earned(car::champion(), std::nullopt, 12, &why);
    CHECK(car::has(one, "world_champion") && !car::has(one, "giant_killer"));
    auto c = car::champion();
    c.complete = false;
    CHECK(tc::titles_earned(c, std::nullopt, 24, &why).empty());
    c = car::champion();
    c.player_p1_drivers = false;
    CHECK(tc::titles_earned(c, std::nullopt, 24, &why).empty());
}

TEST(giant_killer_bottom_three)
{
    std::string why;
    CHECK(car::has(tc::titles_earned(car::champion(), car::start_with_player_at(7), 24, &why), "giant_killer"));
    CHECK(!car::has(tc::titles_earned(car::champion(), car::start_with_player_at(6), 24, &why), "giant_killer"));
    auto none = tc::titles_earned(car::champion(), std::nullopt, 24, &why);
    CHECK(car::has(none, "world_champion") && !car::has(none, "giant_killer"));
    CHECK(why.find("no season-start snapshot") != std::string::npos);
    auto other_season = car::start_with_player_at(9);
    other_season.season_index = 1;
    CHECK(!car::has(tc::titles_earned(car::champion(), other_season, 24, &why), "giant_killer"));
}

TEST(constructors_only_my_team)
{
    std::string why;
    auto c = car::champion(false);
    c.player_p1_constructors = true;
    CHECK(!car::has(tc::titles_earned(c, std::nullopt, 24, &why), "constructors_champion"));
    c.my_team = true;
    CHECK(car::has(tc::titles_earned(c, std::nullopt, 24, &why), "constructors_champion"));
}

TEST(counted_rounds_per_season)
{
    tc::RaceRecord r;
    r.career_key = "dc-1";
    r.season_index = 0;
    r.date = "2026-12-13";
    r.track = "a";
    std::vector<tc::RaceRecord> rs{r, r}; // a sprint and a feature race: one round
    r.track = "b";
    rs.push_back(r);
    r.season_index = 1;
    rs.push_back(r);
    r.season_index = 0;
    r.career_key = "dc-2";
    rs.push_back(r);
    r.career_key = "dc-1";
    r.track = "c";
    r.dev = true;
    rs.push_back(r);
    CHECK(tc::counted_rounds(rs, "dc-1", 0) == 2);
}

TEST(season_start_round_trip)
{
    tc::SeasonStart s = car::start_with_player_at(3);
    s.season_index = 2;
    auto back = tc::season_start_from_line(tc::season_start_line(s));
    CHECK(back && back->season_index == 2 && back->team_order == s.team_order);
    CHECK(!tc::season_start_from_line("start,x,1;2"));

    std::string text = tc::season_start_line(s) + "\n" + tc::title_line(2, "world_champion") + "\njunk\n";
    tc::CareerFile f = tc::load_career(text);
    CHECK(f.starts.size() == 1 && f.titles.size() == 1 && f.titles[0].first == 2 &&
          f.titles[0].second == "world_champion" && f.skipped == 1);
    CHECK(f.start_for(2) && !f.start_for(3));
}
