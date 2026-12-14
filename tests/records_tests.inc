// Task 2: the catalogue and the record files.
#include "catalogue.hpp"
#include "records.hpp"

#include <set>
#include <string>

static tc::RaceRecord sample_race()
{
    tc::RaceRecord r;
    r.dev = false;
    r.date = "2026-12-13";
    r.mode = tc::Mode::driver;
    r.career_key = "dc-00020001";
    r.season_index = 1;
    r.season_year = 2026;
    r.season_key = "y2026";
    r.track = "monaco";
    r.team = "ferrari_2026";
    r.grid = 3;
    r.finish_pos = 1;
    r.status = tc::Finish::finished;
    r.laps = 20;
    r.laps_led = 18;
    r.fastest_lap = true;
    r.wet = false;
    r.clean = true;
    r.beat_teammate = 'y';
    r.lowest_pos = 4;
    r.length_km = 66.7f;
    return r;
}

TEST(catalogue_has_25_unique_ids)
{
    CHECK(tc::kTrophies.size() == 25);
    std::set<std::string_view> ids;
    for (const tc::Trophy &t : tc::kTrophies) {
        ids.insert(t.id);
        CHECK(!t.name.empty() && t.name.size() <= 40);
        CHECK(!t.description.empty() && t.description.size() <= 120);
    }
    CHECK(ids.size() == 25);
    CHECK(tc::find_trophy("grand_slam")->target == 0);
    CHECK(tc::find_trophy("centurion")->target == 100);
    CHECK(tc::find_trophy("leader_of_the_pack")->target == 100);
    CHECK(tc::find_trophy("double_digits")->target == 10);
    CHECK(tc::find_trophy("grand_tour")->target == 24);
    CHECK(tc::find_trophy("globetrotter")->target == 10);
    CHECK(tc::find_trophy("journeyman")->target == 5);
    CHECK(tc::find_trophy("time_traveller")->target == 5);
    CHECK(tc::find_trophy("purple_patch")->target == 10);
    CHECK(tc::find_trophy("teammate_destroyer")->target == 10);
    CHECK(tc::find_trophy("podium_collector")->target == 25);
    CHECK(tc::find_trophy("nope") == nullptr);
    CHECK(tc::kTrophies.back().id == "hall_of_fame");
}

TEST(race_line_round_trip)
{
    tc::RaceRecord r = sample_race();
    auto back = tc::race_from_line(tc::to_line(r));
    CHECK(back.has_value());
    if (!back)
        return;
    CHECK(back->version == 2 && !back->dev && back->date == "2026-12-13" && back->mode == tc::Mode::driver);
    CHECK(back->career_key == "dc-00020001" && back->season_index == 1 && back->season_year == 2026);
    CHECK(back->season_key == "y2026" && back->track == "monaco" && back->team == "ferrari_2026");
    CHECK(back->grid == 3 && back->finish_pos == 1 && back->status == tc::Finish::finished);
    CHECK(back->laps == 20 && back->laps_led == 18 && back->fastest_lap && !back->wet && back->clean);
    CHECK(back->beat_teammate == 'y' && back->lowest_pos == 4);
    CHECK(back->length_km > 66.6f && back->length_km < 66.8f);

    r.track = "a,b";
    r.season_key = "swofty.x/f1_2017\r\n";
    auto odd = tc::race_from_line(tc::to_line(r));
    CHECK(odd && odd->track == "a_b" && odd->season_key == "swofty.x/f1_2017__");
}

TEST(bad_lines_skipped)
{
    std::string good = tc::to_line(sample_race());
    std::string truncated = good.substr(0, good.size() / 2);
    std::string future = good;
    future.replace(0, 1, "3"); // version 3: from a later build
    std::string text = good + "\r\n\n" + good + "\n" + future + "\n" + truncated;
    auto loaded = tc::load_races(text);
    CHECK(loaded.rows.size() == 2);
    CHECK(loaded.skipped == 2);
}

TEST(lap_and_unlock_round_trip)
{
    tc::LapLed l{true, "2026-12-13", "1734000000000", 7};
    auto lb = tc::lap_from_line(tc::to_line(l));
    CHECK(lb && lb->dev && lb->date == "2026-12-13" && lb->session_id == "1734000000000" && lb->lap == 7);

    tc::Unlock u{"grand_slam", "2026-12-13", "race:2026-12-13:monaco", false};
    auto ub = tc::unlock_from_line(tc::to_line(u));
    CHECK(ub && ub->id == "grand_slam" && ub->date == "2026-12-13" && ub->source == "race:2026-12-13:monaco" && !ub->dev);

    auto laps = tc::load_laps(tc::to_line(l) + "\ngarbage\n");
    CHECK(laps.rows.size() == 1 && laps.skipped == 1);
    auto unlocks = tc::load_unlocks(tc::to_line(u) + "\n");
    CHECK(unlocks.rows.size() == 1 && unlocks.skipped == 0);
}

TEST(append_after_partial_line)
{
    // I2: a file whose last line was cut off needs a newline before the next append
    std::string good = tc::to_line(sample_race());
    std::string cut = good.substr(0, good.size() / 2);
    CHECK(tc::needs_newline(cut));
    CHECK(!tc::needs_newline(good + "\n"));
    CHECK(!tc::needs_newline(""));
    std::string text = cut + (tc::needs_newline(cut) ? "\n" : "") + good + "\n";
    auto loaded = tc::load_races(text);
    CHECK(loaded.rows.size() == 1 && loaded.skipped == 1);
}

TEST(length_is_locale_free)
{
    // I5: the length is written with a '.' whatever the C locale, and read back without it
    tc::RaceRecord r = sample_race();
    r.length_km = 305.25f;
    std::string line = tc::to_line(r);
    std::string tail = ",-1,0"; // version 2: others_out and p_penultimate follow the length
    CHECK(line.size() > 10 && line.substr(line.size() - tail.size()) == tail);
    std::string head = line.substr(0, line.size() - tail.size());
    CHECK(head.substr(head.size() - 5) == "305.2" || head.substr(head.size() - 5) == "305.3");
    auto back = tc::race_from_line(line);
    CHECK(back && back->length_km > 305.f && back->length_km < 305.5f);
    CHECK(!tc::race_from_line(head.substr(0, head.size() - 5) + "305,2" + tail));
}

// Redesign Task 3: version 2 lines, and taking one trophy out of trophies.csv.
static const char *kV1Line = "1,n,2026-12-13,d,dc-00020001,1,2026,y2026,monaco,ferrari_2026,3,1,3,20,18,y,n,y,y,4,66.7";

TEST(v2_round_trips)
{
    tc::RaceRecord r = sample_race();
    r.others_out = 5;
    r.p_penultimate = 2;
    auto back = tc::race_from_line(tc::to_line(r));
    CHECK(back && back->version == 2 && back->others_out == 5 && back->p_penultimate == 2);
    r.others_out = -1;
    r.p_penultimate = 0;
    auto unknown = tc::race_from_line(tc::to_line(r));
    CHECK(unknown && unknown->others_out == -1 && unknown->p_penultimate == 0);
}

TEST(v1_line_defaults_new_fields_to_unknown)
{
    auto r = tc::race_from_line(kV1Line);
    CHECK(r && r->version == 1 && r->others_out == -1 && r->p_penultimate == 0);
    CHECK(r && r->finish_pos == 1 && r->season_key == "y2026");
}

TEST(mixed_v1_v2_file_loads_both)
{
    tc::RaceRecord r = sample_race();
    r.others_out = 6;
    std::string text = std::string(kV1Line) + "\n" + tc::to_line(r) + "\n";
    auto loaded = tc::load_races(text);
    CHECK(loaded.rows.size() == 2 && loaded.skipped == 0);
    if (loaded.rows.size() == 2)
        CHECK(loaded.rows[0].others_out == -1 && loaded.rows[1].others_out == 6);
}

TEST(v2_line_needs_23_fields)
{
    std::string good = tc::to_line(sample_race());
    std::string short_v2 = good.substr(0, good.rfind(','));
    CHECK(!tc::race_from_line(short_v2));
    std::string v1_long = std::string(kV1Line) + ",5,2";
    CHECK(!tc::race_from_line(v1_long));
}

TEST(without_unlock_drops_only_that_id)
{
    std::string text = "survivor,2026-12-14,race:2026-12-14:monaco,n\r\n"
                       "maiden_win,2026-12-13,race:2026-12-13:bahrain,n\n"
                       "survivor_extra,2026-12-14,career,n\n";
    CHECK(tc::unlock_line_matches("survivor,2026-12-14,race:x,n", "survivor"));
    CHECK(!tc::unlock_line_matches("survivor_extra,2026-12-14,career,n", "survivor"));
    std::string out = tc::without_unlock(text, "survivor");
    CHECK(out == "maiden_win,2026-12-13,race:2026-12-13:bahrain,n\nsurvivor_extra,2026-12-14,career,n\n");
    CHECK(tc::without_unlock(out, "nothing") == out);
}

TEST(without_unlock_keeps_cut_off_last_line)
{
    std::string text = "survivor,2026-12-14,career,n\nmaiden_win,2026-12-13,career,n";
    CHECK(tc::without_unlock(text, "survivor") == "maiden_win,2026-12-13,career,n");
}
