// 1.1 Task 4: the stats model.
#include "stats.hpp"

namespace st {
inline tc::RaceRecord race(int finish, std::string track = "silverstone", std::string team = "ferrari_26", int grid = 3,
                           tc::Finish fin = tc::Finish::finished)
{
    tc::RaceRecord r;
    r.date = "2026-12-14";
    r.track = track;
    r.team = team;
    r.grid = grid;
    r.finish_pos = finish;
    r.status = fin;
    r.laps = 10;
    r.length_km = 100;
    return r;
}
inline const tc::StatLine *line(const std::vector<tc::StatGroup> &g, std::string_view label)
{
    for (const auto &grp : g)
        for (const auto &l : grp.lines)
            if (l.label == label)
                return &l;
    return nullptr;
}
} // namespace st

TEST(stats_empty_history_shows_dashes)
{
    auto g = tc::build_stats({}, {}, false);
    CHECK(g.size() == 3 && g[0].name == "TOTALS" && g[1].name == "FAVOURITES" && g[2].name == "BEST STREAKS");
    CHECK(g[0].lines.size() == 8 && g[1].lines.size() == 3 && g[2].lines.size() == 3);
    CHECK(g[0].cols == 4 && g[1].cols == 1 && g[2].cols == 3);
    for (const auto &grp : g)
        for (const auto &l : grp.lines)
            CHECK(l.value == "-");
    CHECK(tc::stats_race_count({}, false) == 0);
}

TEST(stats_totals_count_release_races_only)
{
    std::vector<tc::RaceRecord> rs{st::race(1, "monza", "ferrari_26", 1), st::race(3), st::race(12)};
    rs[0].fastest_lap = true;
    rs[0].wet = true;
    auto dev = st::race(1);
    dev.dev = true;
    rs.push_back(dev);
    std::vector<tc::LapLed> laps{{false, "2026-12-14", "a", 1}, {false, "2026-12-14", "a", 2}, {true, "2026-12-14", "b", 1}};
    auto g = tc::build_stats(rs, laps, false);
    CHECK(st::line(g, "RACES")->value == "3");
    CHECK(st::line(g, "WINS")->value == "1");
    CHECK(st::line(g, "PODIUMS")->value == "2");
    CHECK(st::line(g, "POLES")->value == "1");
    CHECK(st::line(g, "LAPS LED")->value == "2");
    CHECK(st::line(g, "FASTEST LAPS")->value == "1");
    CHECK(st::line(g, "WET WINS")->value == "1");
    CHECK(st::line(g, "KM DRIVEN")->value == "300");
    CHECK(st::line(g, "WINS")->extra.size() >= 1 && st::line(g, "WINS")->extra[0] == "33% WIN RATE");
    CHECK(tc::stats_race_count(rs, false) == 3 && tc::stats_race_count(rs, true) == 4);
}

TEST(stats_distance_formats_with_comma)
{
    auto r = st::race(5);
    r.length_km = 1234.4f;
    CHECK(st::line(tc::build_stats(std::vector<tc::RaceRecord>{r}, {}, false), "KM DRIVEN")->value == "1,234");
    CHECK(tc::thousands(1234567) == "1,234,567" && tc::thousands(999) == "999" && tc::thousands(0) == "0");
}

TEST(stats_best_track_tie_goes_to_most_recent)
{
    std::vector<tc::RaceRecord> rs{st::race(1, "monza"), st::race(1, "interlagos"), st::race(4, "monza")};
    auto g = tc::build_stats(rs, {}, false);
    const auto *best = st::line(g, "BEST TRACK");
    CHECK(best->value == "INTERLAGOS" && best->sub == "1 WIN");
    CHECK(st::line(g, "MOST RACED")->value == "MONZA" && st::line(g, "MOST RACED")->sub == "2 RACES");
}

TEST(stats_best_team_uses_family)
{
    std::vector<tc::RaceRecord> rs{st::race(1, "a", "red_bull_25"), st::race(1, "b", "red_bull_26"),
                                   st::race(1, "c", "ferrari_26")};
    const auto *t = st::line(tc::build_stats(rs, {}, false), "BEST TEAM");
    CHECK(t->value == "RED BULL" && t->sub == "2 WINS");
}

TEST(stats_streaks_match_derive_runs)
{
    std::vector<tc::RaceRecord> rs{st::race(1), st::race(1), st::race(2), st::race(1), st::race(9),
                                   st::race(5, "x", "y", 3, tc::Finish::dnf), st::race(3)};
    auto g = tc::build_stats(rs, {}, false);
    CHECK(st::line(g, "WINS IN A ROW")->value == "2");
    CHECK(st::line(g, "PODIUMS IN A ROW")->value == "4");
    CHECK(st::line(g, "FINISHES IN A ROW")->value == "5");
}

TEST(stats_no_wins_favourite_shows_dash)
{
    auto g = tc::build_stats(std::vector<tc::RaceRecord>{st::race(6)}, {}, false);
    CHECK(st::line(g, "BEST TRACK")->value == "-" && st::line(g, "MOST RACED")->value == "SILVERSTONE");
}

TEST(stats_km_counts_finished_races_only)
{
    auto fin = st::race(5);
    auto dnf = st::race(18, "spa", "ferrari_26", 3, tc::Finish::dnf);
    dnf.length_km = 305;
    CHECK(st::line(tc::build_stats(std::vector<tc::RaceRecord>{fin, dnf}, {}, false), "KM DRIVEN")->value == "100");
}

TEST(stats_best_team_shows_the_real_name)
{
    auto name = [](const char *key) {
        return st::line(tc::build_stats(std::vector<tc::RaceRecord>{st::race(1, "a", key)}, {}, false), "BEST TEAM")->value;
    };
    CHECK(name("alphatauri_26") == "RACING BULLS" && name("gm_cadillac_26") == "CADILLAC" && name("haas_26") == "HAAS");
}
