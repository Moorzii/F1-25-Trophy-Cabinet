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

TEST(hall_of_fame_needs_every_other)
{
    // build a history that unlocks everything but one trophy, then the last one
    std::vector<tc::RaceRecord> rs;
    for (int i = 0; i < 50; i++) {
        auto r = der::win(1);
        r.track = i == 0 ? "monaco" : "track" + std::to_string(i % 24);
        r.season_key = "s" + std::to_string(i % 5);
        r.team = i < 30 ? "t0" : "t" + std::to_string(i % 5); // journeyman, and loyalty (t0)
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
        if (i == 3) { r.team = "ferrari_26"; r.track = "monza"; } // hometown hero
        if (i == 4) r.lowest_pos = 20;                             // comeback kid
        if (i == 5) r.length_km = 305;                             // marathon man
        r.teammate_pos = i == 6 ? 11 : 2;                          // lone wolf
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
    CHECK(der::get(almost, "hall_of_fame").count == 38 && der::get(almost, "hall_of_fame").target == 39);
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
    CHECK(fresh.size() == 6); // maiden_win, double_digits, hat_trick, iron_man, unstoppable, podium_run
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

TEST(catalogue_has_40_unique_ids_and_old_ids_kept)
{
    CHECK(tc::kTrophies.size() == 40);
    std::set<std::string_view> ids;
    for (const tc::Trophy &t : tc::kTrophies)
        ids.insert(t.id);
    CHECK(ids.size() == 40);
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
    CHECK(gold == 9 && silver == 18);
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

// 1.1 Task 2: the 10 new trophies
namespace der {
inline tc::RaceRecord with(tc::RaceRecord r, std::function<void(tc::RaceRecord &)> f) { f(r); return r; }
inline std::vector<tc::RaceRecord> cat(std::vector<tc::RaceRecord> a, const std::vector<tc::RaceRecord> &b)
{
    a.insert(a.end(), b.begin(), b.end());
    return a;
}
} // namespace der

TEST(pole_sitter_counts_wins_from_grid_p1)
{
    CHECK(!der::unlocked(der::cat(der::times(9, der::win(1)), {der::win(2)}), "pole_sitter"));
    CHECK(der::unlocked(der::times(10, der::win(1)), "pole_sitter"));
}

TEST(unstoppable_needs_five_wins_in_a_row)
{
    auto four = der::cat(der::cat(der::times(4, der::win()), {der::race(2)}), der::times(4, der::win()));
    CHECK(!der::unlocked(four, "unstoppable"));
    CHECK(der::unlocked(der::cat({der::race(5)}, der::times(5, der::win())), "unstoppable"));
}

TEST(storm_chaser_counts_wet_wins)
{
    auto wet = der::with(der::win(), [](tc::RaceRecord &r) { r.wet = true; });
    CHECK(!der::unlocked(der::cat(der::times(4, wet), der::times(3, der::win())), "storm_chaser"));
    CHECK(der::unlocked(der::times(5, wet), "storm_chaser"));
}

TEST(clean_streak_needs_five_clean_finishes_in_a_row)
{
    auto clean = der::with(der::race(6), [](tc::RaceRecord &r) { r.clean = true; });
    auto dnf = der::with(der::race(18, 3, tc::Finish::dnf), [](tc::RaceRecord &r) { r.clean = true; });
    CHECK(!der::unlocked(der::cat(der::cat(der::times(4, clean), {dnf}), der::times(4, clean)), "clean_streak"));
    CHECK(der::unlocked(der::times(5, clean), "clean_streak"));
}

TEST(hometown_hero_ferrari_at_monza)
{
    auto monza = der::with(der::win(), [](tc::RaceRecord &r) { r.track = "monza"; r.team = "ferrari_26"; });
    CHECK(der::unlocked({monza}, "hometown_hero"));
    auto uk = der::with(der::win(), [](tc::RaceRecord &r) { r.track = "silverstone"; r.team = "mclaren_26"; });
    CHECK(der::unlocked({uk}, "hometown_hero"));
    auto lost = der::with(der::race(2), [](tc::RaceRecord &r) { r.track = "monza"; r.team = "ferrari_26"; });
    CHECK(!der::unlocked({lost}, "hometown_hero"));
}

TEST(hometown_hero_unknown_team_never)
{
    auto odd = der::with(der::win(), [](tc::RaceRecord &r) { r.track = "silverstone"; r.team = "force_x_08"; });
    CHECK(!der::unlocked({odd}, "hometown_hero"));
    auto wrong = der::with(der::win(), [](tc::RaceRecord &r) { r.track = "monza"; r.team = "mclaren_26"; });
    CHECK(!der::unlocked({wrong}, "hometown_hero"));
    CHECK(tc::home_race("Ferrari", "MONZA") && !tc::home_race("", "") && !tc::home_race("audi", "monza"));
}

TEST(podium_run_needs_five_podiums_in_a_row)
{
    std::vector<tc::RaceRecord> run = {der::race(3), der::race(2), der::win(), der::race(3)};
    CHECK(!der::unlocked(der::cat(der::cat(run, {der::race(4)}), run), "podium_run"));
    CHECK(der::unlocked(der::cat(run, {der::race(2)}), "podium_run"));
}

TEST(comeback_kid_needs_p20_or_lower_in_a_win)
{
    auto w19 = der::with(der::win(), [](tc::RaceRecord &r) { r.lowest_pos = 19; });
    auto w20 = der::with(der::win(), [](tc::RaceRecord &r) { r.lowest_pos = 20; });
    auto p2 = der::with(der::race(2), [](tc::RaceRecord &r) { r.lowest_pos = 22; });
    CHECK(!der::unlocked({w19, p2}, "comeback_kid"));
    CHECK(der::unlocked({w20}, "comeback_kid"));
}

TEST(marathon_man_needs_300_km_finished)
{
    auto km = [](float k, tc::Finish st = tc::Finish::finished) {
        return der::with(der::race(12, 3, st), [k](tc::RaceRecord &r) { r.length_km = k; });
    };
    CHECK(!der::unlocked({km(299.9f)}, "marathon_man"));
    CHECK(der::unlocked({km(300.0f)}, "marathon_man"));
    CHECK(!der::unlocked({km(305.f, tc::Finish::dnf)}, "marathon_man"));
}

TEST(lone_wolf_teammate_outside_top_ten)
{
    auto mate = [](int pos) { return der::with(der::win(), [pos](tc::RaceRecord &r) { r.teammate_pos = pos; }); };
    CHECK(der::unlocked({mate(11)}, "lone_wolf"));
    CHECK(!der::unlocked({mate(10)}, "lone_wolf"));
    CHECK(der::unlocked({mate(99)}, "lone_wolf"));
    CHECK(!der::unlocked({mate(0)}, "lone_wolf"));
    auto lost = der::with(der::race(2), [](tc::RaceRecord &r) { r.teammate_pos = 15; });
    CHECK(!der::unlocked({lost}, "lone_wolf"));
}

TEST(loyalty_counts_wins_per_team_family)
{
    auto rb = [](const char *t) { return der::with(der::win(), [t](tc::RaceRecord &r) { r.team = t; }); };
    CHECK(der::unlocked(der::cat(der::times(10, rb("red_bull_25")), der::times(10, rb("red_bull_26"))), "loyalty"));
    CHECK(!der::unlocked(der::cat(der::times(19, rb("red_bull_26")), {rb("ferrari_26")}), "loyalty"));
    auto p = der::get(tc::derive(der::times(7, rb("mclaren_26")), {}, {}), "loyalty");
    CHECK(p.count == 7 && p.target == 20);
}

TEST(hall_of_fame_needs_39)
{
    auto hof = der::get(tc::derive({}, {}, {}), "hall_of_fame");
    CHECK(hof.target == 39 && !hof.unlocked);
}

TEST(hometown_hero_accepts_track_name_styles)
{
    // the game names some tracks by place ("brazil", "melbourne"): Austin may be "texas", Silverstone "great_britain"
    CHECK(tc::home_race("haas", "texas") && tc::home_race("cadillac", "austin"));
    CHECK(tc::home_race("mclaren", "great_britain") && tc::home_race("williams", "silverstone"));
    CHECK(tc::home_race("ferrari", "italy") && !tc::home_race("ferrari", "texas"));
}

// 1.2: NEXT UP, the counter trophy closest to done
TEST(next_up_picks_the_closest_counter)
{
    auto p = tc::derive(der::times(8, der::win()), {}, {}); // double_digits 8/10, half_century 8/50, pole_sitter 0/10
    auto n = tc::next_up(p);
    CHECK(n && n->id == "double_digits" && n->count == 8 && n->target == 10 && n->to_go == "2 TO GO");
}

TEST(next_up_ignores_unlocked_and_untouched)
{
    std::array<tc::Progress, tc::kTrophyCount> p{};
    for (size_t i = 0; i < tc::kTrophyCount; i++) {
        p[i].id = tc::kTrophies[i].id;
        p[i].target = tc::kTrophies[i].target;
    }
    CHECK(!tc::next_up(p)); // nothing started
    auto at = [&](std::string_view id) -> tc::Progress & {
        for (auto &x : p)
            if (x.id == id)
                return x;
        return p[0];
    };
    at("double_digits").count = 10;
    at("double_digits").unlocked = true;  // done: skipped
    at("loyalty").count = 15;             // 15/20 = 0.75, 5 to go
    at("pole_sitter").count = 15 * 10 / 20 + 0; // 7/10 = 0.7
    at("storm_chaser").count = 4;         // 4/5 = 0.8: the closest
    auto n = tc::next_up(p);
    CHECK(n && n->id == "storm_chaser" && n->to_go == "1 TO GO");
    at("storm_chaser").count = 3;         // 0.6
    at("journeyman").count = 3;           // 3/5 = 0.6, tie: fewer to go wins (journeyman 2 vs storm 2), then catalogue order
    n = tc::next_up(p);
    CHECK(n && n->id == "loyalty");
}

// 1.2: Hall of Fame counts trophies kept in trophies.csv, not only the ones the history derives
TEST(hall_of_fame_due_counts_kept_unlocks)
{
    std::array<tc::Progress, tc::kTrophyCount> p{};
    for (size_t i = 0; i < tc::kTrophyCount; i++) {
        p[i].id = tc::kTrophies[i].id;
        p[i].unlocked = p[i].id != "hall_of_fame" && p[i].id != "world_champion";
    }
    std::vector<tc::Unlock> u;
    CHECK(!tc::hall_of_fame_due(p, u, false));
    u.push_back({"world_champion", "2026-12-20", "career", true}); // a dev unlock doesn't count in a release
    CHECK(!tc::hall_of_fame_due(p, u, false) && tc::hall_of_fame_due(p, u, true));
    u.push_back({"world_champion", "2026-12-21", "career", false});
    CHECK(tc::hall_of_fame_due(p, u, false));
    u.push_back({"hall_of_fame", "2026-12-22", "career", false}); // already kept: not due again
    CHECK(!tc::hall_of_fame_due(p, u, false));
}

TEST(next_up_skips_a_kept_trophy)
{
    auto p = tc::derive(der::times(8, der::win()), {}, {});
    std::vector<tc::Unlock> kept{{"double_digits", "2026-12-20", "history", false}};
    auto n = tc::next_up(p, kept, false);
    CHECK(n && n->id != "double_digits");
    kept[0].dev = true; // a dev unlock doesn't count in a release
    CHECK(tc::next_up(p, kept, false)->id == "double_digits");
}

TEST(next_up_leaves_out_hall_of_fame)
{
    std::array<tc::Progress, tc::kTrophyCount> p{};
    for (size_t i = 0; i < tc::kTrophyCount; i++) {
        p[i].id = tc::kTrophies[i].id;
        p[i].unlocked = p[i].id != "hall_of_fame" && p[i].id != "world_champion";
    }
    p.back().count = 38;
    p.back().target = 39;
    CHECK(!tc::next_up(p));
}

// 1.2: the game's own keys (from a real install): Racing Bulls is "alphatauri", Cadillac is "gm_cadillac"
TEST(hometown_hero_uses_the_games_team_keys)
{
    CHECK(tc::home_race(tc::team_family("alphatauri_26"), "imola") && tc::home_race(tc::team_family("alphatauri"), "imola"));
    CHECK(tc::home_race(tc::team_family("gm_cadillac_26"), "texas"));
    CHECK(tc::home_race(tc::team_family("haas_26"), "texas") && tc::home_race(tc::team_family("aston_martin_26"), "silverstone"));
    CHECK(!tc::home_race(tc::team_family("alphatauri_26"), "silverstone"));
}
