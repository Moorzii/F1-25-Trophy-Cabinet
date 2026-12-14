// Task 4: deriving every trophy from the records.
#include "trophies.hpp"

namespace der {

inline tc::RaceRecord race(int finish, int grid = 3, tc::Finish st = tc::Finish::finished)
{
    tc::RaceRecord r;
    r.date = "2026-12-13";
    r.track = "silverstone";
    r.team = "ferrari_2026";
    r.season_key = "stock";
    r.grid = grid;
    r.finish_pos = finish;
    r.status = st;
    r.laps = 10;
    r.laps_led = 0;
    r.lowest_pos = finish;
    r.length_km = 100;
    return r;
}

inline tc::RaceRecord win(int grid = 3) { return race(1, grid); }

inline const tc::Progress &get(const std::array<tc::Progress, tc::kTrophyCount> &all, std::string_view id)
{
    for (const tc::Progress &p : all)
        if (p.id == id)
            return p;
    static tc::Progress none{};
    return none;
}

inline bool unlocked(std::vector<tc::RaceRecord> races, std::string_view id, std::vector<tc::LapLed> laps = {},
                     tc::CareerFacts facts = {})
{
    return get(tc::derive(races, laps, facts), id).unlocked;
}

inline std::vector<tc::RaceRecord> times(int n, tc::RaceRecord r)
{
    return std::vector<tc::RaceRecord>(size_t(n), r);
}

} // namespace der

TEST(maiden_win_yes_no)
{
    CHECK(der::unlocked({der::win()}, "maiden_win"));
    CHECK(!der::unlocked({der::race(2), der::race(1, 3, tc::Finish::dsq)}, "maiden_win"));
}

TEST(double_digits_counts)
{
    auto p = der::get(tc::derive(der::times(9, der::win()), {}, {}), "double_digits");
    CHECK(!p.unlocked && p.count == 9 && p.target == 10);
    CHECK(der::unlocked(der::times(10, der::win()), "double_digits"));
}

TEST(hat_trick_needs_a_row)
{
    CHECK(der::unlocked({der::win(), der::win(), der::win()}, "hat_trick"));
    CHECK(!der::unlocked({der::win(), der::win(), der::race(2), der::win()}, "hat_trick"));
}

TEST(streak_broken_by_dnf)
{
    CHECK(!der::unlocked({der::win(), der::win(), der::race(9, 3, tc::Finish::dnf), der::win()}, "hat_trick"));
    auto iron = der::times(9, der::race(5));
    iron.push_back(der::race(5, 3, tc::Finish::retired));
    iron.push_back(der::race(5));
    CHECK(!der::unlocked(iron, "iron_man"));
    CHECK(der::unlocked(der::times(10, der::race(12)), "iron_man"));
}

TEST(from_the_back_p15_yes_p14_no)
{
    CHECK(der::unlocked({der::win(15)}, "from_the_back"));
    CHECK(!der::unlocked({der::win(14)}, "from_the_back"));
    CHECK(!der::unlocked({der::win(0)}, "from_the_back")); // grid unknown
}

TEST(phoenix_yes_no)
{
    auto r = der::win();
    r.lowest_pos = 10;
    CHECK(der::unlocked({r}, "phoenix"));
    r.lowest_pos = 9;
    CHECK(!der::unlocked({r}, "phoenix"));
}

TEST(rain_master_yes_no)
{
    auto r = der::win();
    r.wet = true;
    CHECK(der::unlocked({r}, "rain_master"));
    auto p2 = der::race(2);
    p2.wet = true;
    CHECK(!der::unlocked({p2, der::win()}, "rain_master"));
}

TEST(grand_slam_and_lights_to_flag)
{
    auto r = der::win(1);
    r.fastest_lap = true;
    r.laps_led = 10;
    CHECK(der::unlocked({r}, "grand_slam") && der::unlocked({r}, "lights_to_flag"));
    auto no_fl = r;
    no_fl.fastest_lap = false;
    CHECK(!der::unlocked({no_fl}, "grand_slam") && der::unlocked({no_fl}, "lights_to_flag"));
    auto missed_lap = r;
    missed_lap.laps_led = 9;
    CHECK(!der::unlocked({missed_lap}, "grand_slam") && !der::unlocked({missed_lap}, "lights_to_flag"));
    auto p2_start = r;
    p2_start.grid = 2;
    CHECK(!der::unlocked({p2_start}, "grand_slam"));
    auto no_laps = r;
    no_laps.laps = 0;
    no_laps.laps_led = 0;
    CHECK(!der::unlocked({no_laps}, "lights_to_flag")); // nothing sampled is not "every lap"
}

TEST(clean_sheet_yes_no)
{
    auto r = der::race(8);
    r.clean = true;
    CHECK(der::unlocked({r}, "clean_sheet"));
    CHECK(!der::unlocked({der::race(8)}, "clean_sheet"));
}

TEST(purple_patch_counts)
{
    auto r = der::race(4);
    r.fastest_lap = true;
    CHECK(der::unlocked(der::times(10, r), "purple_patch"));
    CHECK(!der::unlocked(der::times(9, r), "purple_patch"));
}

TEST(monaco_crown_yes_no)
{
    auto r = der::win();
    r.track = "Monaco";
    CHECK(der::unlocked({r}, "monaco_crown"));
    r.track = "monaco_reverse";
    CHECK(!der::unlocked({r}, "monaco_crown"));
    auto p2 = der::race(2);
    p2.track = "monaco";
    CHECK(!der::unlocked({p2}, "monaco_crown"));
}

TEST(circuits_count_distinct_wins)
{
    std::vector<tc::RaceRecord> rs;
    for (int i = 0; i < 10; i++) {
        auto r = der::win();
        r.track = "track" + std::to_string(i);
        rs.push_back(r);
        rs.push_back(r); // a second win at the same circuit adds nothing
    }
    auto all = tc::derive(rs, {}, {});
    CHECK(der::get(all, "globetrotter").unlocked && der::get(all, "globetrotter").count == 10);
    CHECK(!der::get(all, "grand_tour").unlocked && der::get(all, "grand_tour").count == 10);
}

TEST(time_traveller_and_journeyman)
{
    std::vector<tc::RaceRecord> rs;
    for (int i = 0; i < 5; i++) {
        auto r = der::win();
        r.season_key = "season" + std::to_string(i);
        r.team = "team" + std::to_string(i);
        rs.push_back(r);
    }
    CHECK(der::unlocked(rs, "time_traveller") && der::unlocked(rs, "journeyman"));
    rs.pop_back();
    auto p2 = der::race(2);
    p2.season_key = "season9";
    p2.team = "team9";
    rs.push_back(p2);
    CHECK(!der::unlocked(rs, "time_traveller") && !der::unlocked(rs, "journeyman"));
    auto blank = der::win();
    blank.season_key = "";
    blank.team = "";
    rs.push_back(blank); // empty keys don't count as a season or a team
    CHECK(!der::unlocked(rs, "time_traveller") && !der::unlocked(rs, "journeyman"));
}

TEST(milestones)
{
    CHECK(der::unlocked(der::times(100, der::race(15)), "centurion"));
    auto ninety_nine = der::times(99, der::race(15));
    ninety_nine.push_back(der::race(15, 3, tc::Finish::dnf));
    CHECK(!der::unlocked(ninety_nine, "centurion"));
    CHECK(der::unlocked(der::times(25, der::race(3)), "podium_collector"));
    CHECK(!der::unlocked(der::times(25, der::race(4)), "podium_collector"));
    CHECK(der::unlocked({der::race(5, 15)}, "charge"));
    CHECK(!der::unlocked({der::race(6, 15)}, "charge"));
    CHECK(!der::unlocked({der::race(5, 15, tc::Finish::dnf)}, "charge"));
}

TEST(leader_counts_distinct_laps)
{
    std::vector<tc::LapLed> laps;
    for (int i = 1; i <= 99; i++)
        laps.push_back({false, "2026-12-13", "s1", i});
    laps.push_back({false, "2026-12-13", "s1", 99}); // the same lap twice counts once
    CHECK(!der::unlocked({}, "leader_of_the_pack", laps));
    laps.push_back({false, "2026-12-13", "s2", 1}); // lap 1 of another session is another lap
    CHECK(der::unlocked({}, "leader_of_the_pack", laps));
}

TEST(teammate_destroyer_counts)
{
    auto r = der::race(6);
    r.beat_teammate = 'y';
    CHECK(der::unlocked(der::times(10, r), "teammate_destroyer"));
    CHECK(!der::unlocked(der::times(9, r), "teammate_destroyer"));
}

TEST(career_facts_unlock_titles)
{
    tc::CareerFacts f;
    f.titles = {"world_champion", "constructors_champion"};
    auto all = tc::derive({}, {}, f);
    CHECK(der::get(all, "world_champion").unlocked && der::get(all, "constructors_champion").unlocked);
    CHECK(!der::get(all, "giant_killer").unlocked);
}

TEST(hall_of_fame_needs_29)
{
    // build a history that unlocks everything but one trophy, then the last one
    std::vector<tc::RaceRecord> rs;
    for (int i = 0; i < 50; i++) {
        auto r = der::win(1);
        r.track = i == 0 ? "monaco" : "track" + std::to_string(i % 24);
        r.season_key = "s" + std::to_string(i % 5);
        r.team = "t" + std::to_string(i % 5);
        r.mode = tc::Mode::driver;
        r.career_key = "c1";
        r.season_index = i % 3;
        r.fastest_lap = true;
        r.laps_led = r.laps;
        r.wet = true;
        r.clean = true;
        r.beat_teammate = 'y';
        r.lowest_pos = 10;
        r.p_penultimate = i == 1 ? 2 : 1;
        r.others_out = i == 2 ? 5 : 0;
        rs.push_back(r);
    }
    for (int i = 0; i < 50; i++)
        rs.push_back(der::race(3, 15)); // centurion, podiums, charge: P15 -> P3
    rs.push_back(der::win(15));         // from the back
    std::vector<tc::LapLed> laps;
    for (int i = 1; i <= 100; i++)
        laps.push_back({false, "2026-12-13", "s", i});
    tc::CareerFacts f;
    f.titles = {"world_champion", "constructors_champion"};
    f.driver_titles = {{"c1", 0, 2025}, {"c1", 1, 2026}};
    auto almost = tc::derive(rs, laps, f);
    CHECK(!der::get(almost, "hall_of_fame").unlocked && !der::get(almost, "giant_killer").unlocked);
    CHECK(der::get(almost, "hall_of_fame").count == 28 && der::get(almost, "hall_of_fame").target == 29);
    f.titles.push_back("giant_killer");
    CHECK(der::get(tc::derive(rs, laps, f), "hall_of_fame").unlocked);
}

TEST(dev_rows_ignored)
{
    auto r = der::win();
    r.dev = true;
    tc::LapLed l{true, "2026-12-13", "s", 1};
    CHECK(!der::unlocked({r}, "maiden_win"));
    CHECK(der::get(tc::derive({}, std::vector<tc::LapLed>{l}, {}), "leader_of_the_pack").count == 0);
}

TEST(dev_rows_counted_when_asked)
{
    auto r = der::win();
    r.dev = true;
    std::vector<tc::RaceRecord> rs{r};
    CHECK(der::get(tc::derive(rs, {}, {}, true), "maiden_win").unlocked);
}

TEST(newly_unlocked_diffs_known)
{
    auto all = tc::derive(std::vector<tc::RaceRecord>{der::win(), der::win(), der::win()}, {}, {});
    std::vector<tc::Unlock> known{{"maiden_win", "2026-12-12", "race", false}};
    auto fresh = tc::newly_unlocked(all, known);
    CHECK(fresh.size() == 1 && fresh[0] == "hat_trick");

    std::vector<tc::Unlock> dev_known{{"maiden_win", "2026-12-12", "race", true}};
    CHECK(tc::newly_unlocked(all, dev_known).size() == 2);       // a dev unlock isn't a real one
    CHECK(tc::newly_unlocked(all, dev_known, true).size() == 1); // but under a dev switch it was announced
}

TEST(history_unlocks_silent)
{
    // the first launch after an update: everything history supports and trophies.csv lacks comes back
    std::vector<tc::RaceRecord> rs = der::times(10, der::win());
    auto fresh = tc::newly_unlocked(tc::derive(rs, {}, {}), {});
    CHECK(fresh.size() == 4); // maiden_win, double_digits, hat_trick, iron_man
}

TEST(verdicts_explain)
{
    auto all = tc::derive(std::vector<tc::RaceRecord>{der::win(14)}, {}, {});
    CHECK(der::get(all, "from_the_back").verdict.find("P14") != std::string::npos);
    CHECK(der::get(all, "centurion").verdict == "1/100");
}

TEST(journeyman_counts_teams_not_seasons)
{
    // I3: team badge keys carry the season ("ferrari_2026"); one team across seasons is one team
    CHECK(tc::team_family("ferrari_2026") == "ferrari");
    CHECK(tc::team_family("red_bull_2017") == "red_bull");
    CHECK(tc::team_family("my_team") == "my_team");
    CHECK(tc::team_family("team_") == "team_");
    std::vector<tc::RaceRecord> rs;
    for (int y = 2021; y <= 2025; y++) {
        auto r = der::win();
        r.team = "ferrari_" + std::to_string(y);
        rs.push_back(r);
    }
    CHECK(!der::unlocked(rs, "journeyman"));
    CHECK(der::get(tc::derive(rs, {}, {}), "journeyman").count == 1);
}

// Redesign Task 5: five new trophies and the season tiles.
namespace der {
inline tc::RaceRecord career_win(int season_index, std::string key = "c1")
{
    auto r = win();
    r.mode = tc::Mode::driver;
    r.career_key = key;
    r.season_index = season_index;
    return r;
}
} // namespace der

TEST(half_century_at_50_wins)
{
    CHECK(der::unlocked(der::times(50, der::win()), "half_century"));
    CHECK(!der::unlocked(der::times(49, der::win()), "half_century"));
    CHECK(der::get(tc::derive(der::times(49, der::win()), {}, {}), "half_century").verdict == "49/50");
}

TEST(last_lap_hero_needs_p2_or_lower_before_last_lap)
{
    auto r = der::win();
    r.p_penultimate = 2;
    CHECK(der::unlocked({r}, "last_lap_hero"));
    r.p_penultimate = 1;
    CHECK(!der::unlocked({r}, "last_lap_hero"));
    r.p_penultimate = 0; // unknown: a 1-lap race, or a version 1 record
    CHECK(!der::unlocked({r}, "last_lap_hero"));
    auto second = der::race(2);
    second.p_penultimate = 5;
    CHECK(!der::unlocked({second}, "last_lap_hero"));
}

TEST(survivor_needs_five_others_out_and_a_finish)
{
    auto r = der::race(8);
    r.others_out = 5;
    CHECK(der::unlocked({r}, "survivor"));
    r.others_out = 4;
    CHECK(!der::unlocked({r}, "survivor"));
    r.others_out = -1;
    CHECK(!der::unlocked({r}, "survivor"));
    auto dnf = der::race(15, 3, tc::Finish::dnf);
    dnf.others_out = 6;
    CHECK(!der::unlocked({dnf}, "survivor"));
}

TEST(rookie_sensation_first_season_win)
{
    CHECK(der::unlocked({der::career_win(0)}, "rookie_sensation"));
    CHECK(!der::unlocked({der::career_win(1)}, "rookie_sensation"));
    auto gp = der::win();
    gp.season_index = 0; // a Grand Prix is never a career's first season
    CHECK(!der::unlocked({gp}, "rookie_sensation"));
    auto second = der::career_win(0);
    second.finish_pos = 2;
    CHECK(!der::unlocked({second}, "rookie_sensation"));
}

TEST(back_to_back_consecutive_titles_same_career)
{
    auto with = [](std::vector<tc::CareerFacts::DriverTitle> t) {
        tc::CareerFacts f;
        f.driver_titles = std::move(t);
        return der::get(tc::derive(std::vector<tc::RaceRecord>{}, {}, f), "back_to_back").unlocked;
    };
    CHECK(with({{"c1", 0, 2025}, {"c1", 1, 2026}}));
    CHECK(with({{"c1", 3, 0}, {"c1", 2, 0}}));
    CHECK(!with({{"c1", 0, 2025}, {"c1", 2, 2027}}));
    CHECK(!with({{"c1", 0, 2025}, {"c2", 1, 2026}}));
    CHECK(!with({{"c1", 0, 2025}}));
}

TEST(catalogue_has_30_unique_ids_and_old_order_kept)
{
    CHECK(tc::kTrophies.size() == 30);
    std::set<std::string_view> ids;
    for (const tc::Trophy &t : tc::kTrophies)
        ids.insert(t.id);
    CHECK(ids.size() == 30);
    const char *old[] = {"maiden_win", "double_digits", "hat_trick", "from_the_back", "phoenix", "rain_master",
                         "grand_slam", "lights_to_flag", "clean_sheet", "purple_patch", "monaco_crown", "globetrotter",
                         "grand_tour", "time_traveller", "centurion", "podium_collector", "iron_man",
                         "leader_of_the_pack", "charge", "teammate_destroyer", "journeyman", "world_champion",
                         "giant_killer", "constructors_champion", "hall_of_fame"};
    size_t at = 0;
    for (const tc::Trophy &t : tc::kTrophies)
        if (at < 25 && t.id == old[at])
            at++;
    CHECK(at == 25);
    CHECK(tc::kTrophies.back().id == "hall_of_fame");
    CHECK(tc::find_trophy("half_century")->target == 50);
    CHECK(tc::find_trophy("half_century")->tier == tc::Tier::gold);
    CHECK(tc::find_trophy("last_lap_hero")->tier == tc::Tier::silver);
    CHECK(tc::find_trophy("survivor")->tier == tc::Tier::bronze);
    CHECK(tc::find_trophy("maiden_win")->tier == tc::Tier::bronze);
    CHECK(tc::find_trophy("hall_of_fame")->tier == tc::Tier::gold);
    CHECK(tc::find_trophy("back_to_back")->description == "Win the drivers' title in consecutive seasons.");
    int gold = 0, silver = 0;
    for (const tc::Trophy &t : tc::kTrophies)
        gold += t.tier == tc::Tier::gold, silver += t.tier == tc::Tier::silver;
    CHECK(gold == 7 && silver == 12);
}

TEST(season_tiles_lit_on_win_gold_on_title)
{
    auto w = der::career_win(0);
    w.season_year = 2008;
    w.season_key = "y2008";
    auto lose = der::race(4);
    lose.season_year = 2012;
    tc::CareerFacts f;
    f.driver_titles = {{"c1", 0, 2008}};
    int installed[] = {2025, 2012, 2008};
    auto tiles = tc::season_tiles(std::vector<tc::RaceRecord>{w, lose}, f, installed);
    CHECK(tiles.size() == 3);
    if (tiles.size() == 3) {
        CHECK(tiles[0].year == 2025 && !tiles[0].won && !tiles[0].title);
        CHECK(tiles[1].year == 2012 && !tiles[1].won);
        CHECK(tiles[2].year == 2008 && tiles[2].won && tiles[2].title);
    }
}

TEST(season_tiles_include_installed_years_without_races)
{
    int installed[] = {2017, 2026};
    auto w = der::win();
    w.season_year = 2010; // a season no longer installed still shows: it was won
    auto tiles = tc::season_tiles(std::vector<tc::RaceRecord>{w}, {}, installed);
    CHECK(tiles.size() == 3 && tiles[0].year == 2026 && tiles[1].year == 2017 && tiles[2].year == 2010 && tiles[2].won);
}

TEST(season_slots_cap_at_24_newest_first)
{
    std::vector<int> years;
    for (int y = 2000; y <= 2026; y++)
        years.push_back(y);
    auto w = der::win();
    w.season_year = 2001; // won, but past the 24 newest
    auto tiles = tc::season_tiles(std::vector<tc::RaceRecord>{w}, {}, years);
    auto sl = tc::slots_for(tiles);
    CHECK(sl.total == 27 && sl.more == 3 && sl.won == 1);
    CHECK(sl.slots[0] && sl.slots[0]->year == 2026);
    CHECK(sl.slots[23] && sl.slots[23]->year == 2003);

    int few[] = {2025, 2026};
    auto small = tc::slots_for(tc::season_tiles(std::vector<tc::RaceRecord>{}, {}, few));
    CHECK(small.total == 2 && small.more == 0 && small.slots[1] && !small.slots[2]);
}

TEST(dev_records_excluded_from_season_tiles)
{
    auto w = der::win();
    w.season_year = 2025;
    w.dev = true;
    int installed[] = {2025};
    auto tiles = tc::season_tiles(std::vector<tc::RaceRecord>{w}, {}, installed);
    CHECK(tiles.size() == 1 && !tiles[0].won);
    CHECK(tc::season_tiles(std::vector<tc::RaceRecord>{w}, {}, installed, true)[0].won);
}

TEST(time_traveller_counts_years_across_modes)
{
    std::vector<tc::RaceRecord> rs;
    for (int y : {2008, 2012, 2017, 2025}) {
        auto r = der::win();
        r.season_key = "y" + std::to_string(y);
        rs.push_back(r);
    }
    auto c = der::career_win(0);
    c.season_key = "y2008"; // same season in a career: still one season
    rs.push_back(c);
    CHECK(der::get(tc::derive(rs, {}, {}), "time_traveller").count == 4);
}
