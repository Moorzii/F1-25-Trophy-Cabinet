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

inline const tc::Progress &get(const std::array<tc::Progress, 25> &all, std::string_view id)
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

TEST(hall_of_fame_needs_all_24)
{
    // build a history that unlocks everything but one trophy, then the last one
    std::vector<tc::RaceRecord> rs;
    for (int i = 0; i < 24; i++) {
        auto r = der::win(1);
        r.track = i == 0 ? "monaco" : "track" + std::to_string(i);
        r.season_key = "s" + std::to_string(i % 5);
        r.team = "t" + std::to_string(i % 5);
        r.fastest_lap = true;
        r.laps_led = r.laps;
        r.wet = true;
        r.clean = true;
        r.beat_teammate = 'y';
        r.lowest_pos = 10;
        rs.push_back(r);
    }
    for (int i = 0; i < 75; i++)
        rs.push_back(der::race(3, 15)); // centurion, podiums, charge: P15 -> P3
    rs.push_back(der::win(15));         // from the back
    std::vector<tc::LapLed> laps;
    for (int i = 1; i <= 100; i++)
        laps.push_back({false, "2026-12-13", "s", i});
    tc::CareerFacts f;
    f.titles = {"world_champion", "constructors_champion"};
    auto almost = tc::derive(rs, laps, f);
    CHECK(!der::get(almost, "hall_of_fame").unlocked && !der::get(almost, "giant_killer").unlocked);
    CHECK(der::get(almost, "hall_of_fame").count == 23);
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
