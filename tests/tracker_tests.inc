// Task 3: the per-race tracker.
#include "race_tracker.hpp"

#include <variant>

namespace trk {

constexpr uint32_t kMe = 0, kMate = 1, kRival = 2;

inline tc::Context ctx()
{
    tc::Context c;
    c.mode = tc::Mode::gp;
    c.season_key = "stock";
    c.date = "2026-12-13";
    c.session_id = "s1";
    c.humans = 1;
    return c;
}

inline tc::CarSnap car(uint32_t v, int pos, int lap)
{
    tc::CarSnap c;
    c.vehicle = v;
    c.racer = true;
    c.player = v == kMe;
    c.ai_driving = v != kMe;
    c.position = pos;
    c.lap = lap;
    c.result_status = 2;
    c.grid = 3;
    c.warnings = 0;
    c.track_limit_warnings = 0;
    c.drive_through = 0;
    c.stop_go = 0;
    c.time_penalty_s = 0.f;
    c.tyre = 'M';
    c.team_key = v == kRival ? "mclaren_2026" : "ferrari_2026";
    return c;
}

// A race session: 20 laps at 5000 m (100 km), you at `pos`, your teammate and a rival behind or ahead.
inline tc::SessionSnap snap(int my_pos, int lap, uint8_t my_status = 2)
{
    tc::SessionSnap s;
    s.type = 15;
    s.game_mode = 1;
    s.player = int(kMe);
    s.generation = 1;
    s.total_laps = 20;
    s.track_length_m = 5000.f;
    s.track = "monaco";
    s.hud_visible = true;
    s.wetness = 0.f;
    tc::CarSnap me = car(kMe, my_pos, lap);
    me.result_status = my_status;
    s.cars = {me, car(kMate, my_pos == 2 ? 3 : 2, lap), car(kRival, my_pos == 1 ? 3 : 1, lap)};
    if (my_pos == 3)
        s.cars[1].position = 2, s.cars[2].position = 1;
    return s;
}

// Drives `laps` completed laps with your position on each, then a finishing frame.
inline std::vector<tc::LapLed> drive(tc::RaceTracker &t, std::vector<int> positions, uint8_t final_status = 3)
{
    std::vector<tc::LapLed> led;
    t.frame(snap(positions.empty() ? 1 : positions[0], 0));
    for (size_t i = 0; i < positions.size(); i++)
        if (auto l = t.frame(snap(positions[i], int(i + 1))))
            led.push_back(*l);
    t.frame(snap(positions.empty() ? 1 : positions.back(), int(positions.size()), final_status));
    return led;
}

inline const tc::RaceRecord *rec(const std::variant<tc::RaceRecord, tc::NotCounted> &v)
{
    return std::get_if<tc::RaceRecord>(&v);
}

inline bool why(const std::variant<tc::RaceRecord, tc::NotCounted> &v, tc::NotCounted n)
{
    auto p = std::get_if<tc::NotCounted>(&v);
    return p && *p == n;
}

} // namespace trk

TEST(counts_a_plain_win)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    auto led = trk::drive(t, {1, 1, 1, 1, 1});
    auto out = t.settle();
    auto r = trk::rec(out);
    CHECK(r != nullptr);
    if (!r)
        return;
    CHECK(r->finish_pos == 1 && r->status == tc::Finish::finished && r->laps_led == 5 && r->laps == 5);
    CHECK(r->track == "monaco" && r->team == "ferrari_2026" && r->mode == tc::Mode::gp && r->season_key == "stock");
    CHECK(r->length_km > 99.9f && r->length_km < 100.1f);
    CHECK(r->lowest_pos == 1 && !r->dev && r->date == "2026-12-13");
    CHECK(led.size() == 5);
    CHECK(led.size() == 5 && led[0].lap == 1 && led[4].lap == 5 && led[0].session_id == "s1");
}

TEST(grid_and_fastest_lap_recorded)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    t.frame(trk::snap(1, 0));
    tc::SessionSnap end = trk::snap(1, 1, 3);
    end.cars[0].grid = 1;
    end.fastest_lap_vehicle = trk::kMe;
    t.frame(end);
    auto r = trk::rec(t.settle());
    CHECK(r && r->grid == 1 && r->fastest_lap);

    tc::RaceTracker u;
    u.begin(trk::ctx());
    tc::SessionSnap first = trk::snap(1, 0);
    first.cars[0].grid.reset(); // the game never gave a grid slot
    u.frame(first);
    tc::SessionSnap other = trk::snap(1, 1, 3);
    other.fastest_lap_vehicle = trk::kRival;
    other.cars[0].grid.reset();
    u.frame(other);
    auto q = trk::rec(u.settle());
    CHECK(q && !q->fastest_lap && q->grid == 0);
}

TEST(quit_is_not_a_race)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    trk::drive(t, {1, 1}, 2); // still running when the session ends
    CHECK(trk::why(t.settle(), tc::NotCounted::quit));
}

TEST(restart_throws_attempt_away)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    trk::drive(t, {1, 1});
    t.restart();
    CHECK(trk::why(t.settle(), tc::NotCounted::restarted));
    t.begin(trk::ctx());
    trk::drive(t, {2, 2});
    auto r = trk::rec(t.settle());
    CHECK(r && r->laps_led == 0 && r->finish_pos == 2);
}

TEST(flashback_overwrites_lap)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    t.frame(trk::snap(1, 0));
    t.frame(trk::snap(1, 1));
    t.frame(trk::snap(1, 2));
    t.frame(trk::snap(2, 3)); // lap 3 ends P2
    t.frame(trk::snap(1, 2)); // flashback into lap 3
    auto again = t.frame(trk::snap(1, 3)); // lap 3 re-driven, ends P1
    t.frame(trk::snap(1, 3, 3));
    auto r = trk::rec(t.settle());
    CHECK(r && r->laps_led == 3 && r->laps == 3 && r->lowest_pos == 1);
    CHECK(again.has_value() && again->lap == 3);
}

TEST(p0_sample_ignored)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    t.frame(trk::snap(1, 0));
    t.frame(trk::snap(1, 1));
    tc::SessionSnap glitch = trk::snap(1, 2);
    for (auto &c : glitch.cars)
        c.position = 0; // the classification is re-sorting
    auto l = t.frame(glitch);
    auto filled = t.frame(trk::snap(1, 2, 3)); // the next good reading of the same lap fills its sample
    auto r = trk::rec(t.settle());
    CHECK(!l.has_value());
    CHECK(filled.has_value() && filled->lap == 2);
    CHECK(r && r->laps_led == 2 && r->lowest_pos == 1 && r->finish_pos == 1);
}

TEST(late_position_change_settles)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    trk::drive(t, {1, 1, 1});
    t.frame(trk::snap(2, 3, 3)); // a penalty drops you to P2 after the line
    auto r = trk::rec(t.settle());
    CHECK(r && r->finish_pos == 2 && r->status == tc::Finish::finished);
}

TEST(player_change_not_counted)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    t.frame(trk::snap(1, 0));
    tc::SessionSnap swapped = trk::snap(1, 1);
    swapped.player = int(trk::kMate);
    swapped.generation = 2;
    t.frame(swapped);
    t.frame(trk::snap(1, 1, 3));
    CHECK(trk::why(t.settle(), tc::NotCounted::player_changed));
}

TEST(exclusions)
{
    auto run = [](auto tweak_ctx, auto tweak_snap) {
        tc::RaceTracker t;
        tc::Context c = trk::ctx();
        tweak_ctx(c);
        t.begin(c);
        tc::SessionSnap a = trk::snap(1, 0), b = trk::snap(1, 1, 3);
        tweak_snap(a);
        tweak_snap(b);
        t.frame(a);
        t.frame(b);
        return t.settle();
    };
    auto none_c = [](tc::Context &) {};
    auto none_s = [](tc::SessionSnap &) {};
    CHECK(trk::why(run(none_c, [](tc::SessionSnap &s) { s.type = 10; }), tc::NotCounted::not_race));
    CHECK(trk::why(run(none_c, [](tc::SessionSnap &s) { s.game_mode = 2; }), tc::NotCounted::time_trial));
    CHECK(trk::why(run(none_c, [](tc::SessionSnap &s) { s.player = -1; }), tc::NotCounted::no_player));
    CHECK(trk::why(run([](tc::Context &c) { c.humans = 2; }, none_s), tc::NotCounted::coop));
    CHECK(trk::why(run(none_c, [](tc::SessionSnap &s) { s.cars[2].ai_driving = false; }), tc::NotCounted::other_human));
    CHECK(trk::why(run([](tc::Context &c) { c.multiplayer_route = true; }, none_s), tc::NotCounted::multiplayer_route));
    CHECK(trk::why(run([](tc::Context &c) { c.in_room = true; }, none_s), tc::NotCounted::in_room));
    CHECK(trk::why(run([](tc::Context &c) { c.excluded_mode = true; }, none_s), tc::NotCounted::excluded_mode));
    CHECK(trk::rec(run(none_c, none_s)) != nullptr);
}

TEST(hidden_hud_human_flag_ignored)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    tc::SessionSnap grid = trk::snap(1, 0);
    grid.hud_visible = false;
    grid.cars[2].ai_driving = false; // on the grid before lights out
    t.frame(grid);
    t.frame(trk::snap(1, 1, 3));
    CHECK(trk::rec(t.settle()) != nullptr);
}

TEST(length_rule)
{
    auto run = [](uint32_t laps, float metres, bool any, bool missing) {
        tc::RaceTracker t;
        tc::Context c = trk::ctx();
        c.any_length = any;
        t.begin(c);
        tc::SessionSnap a = trk::snap(1, 0), b = trk::snap(1, 1, 3);
        for (auto *s : {&a, &b}) {
            s->total_laps = missing ? std::optional<uint32_t>() : std::optional<uint32_t>(laps);
            s->track_length_m = metres;
        }
        t.frame(a);
        t.frame(b);
        return t.settle();
    };
    CHECK(trk::rec(run(19, 3337.f, false, false)) != nullptr);
    CHECK(trk::why(run(17, 3337.f, false, false), tc::NotCounted::too_short));
    CHECK(trk::rec(run(17, 3337.f, true, false)) != nullptr);
    CHECK(trk::why(run(17, 3337.f, false, true), tc::NotCounted::unknown_length));
    CHECK(trk::rec(run(17, 3337.f, true, true)) != nullptr);
}

TEST(no_lap_led_for_short_race)
{
    tc::RaceTracker t;
    tc::Context c = trk::ctx();
    t.begin(c);
    tc::SessionSnap a = trk::snap(1, 0), b = trk::snap(1, 1);
    a.total_laps = b.total_laps = 1;
    t.frame(a);
    CHECK(!t.frame(b).has_value()); // a 5 km race doesn't count, so its laps don't either
}

TEST(clean_rules)
{
    auto run = [](auto tweak, uint32_t total, bool any) {
        tc::RaceTracker t;
        tc::Context c = trk::ctx();
        c.any_length = any;
        t.begin(c);
        tc::SessionSnap a = trk::snap(1, 0), b = trk::snap(1, 1, 3);
        a.total_laps = b.total_laps = total;
        tweak(b.cars[0]);
        t.frame(a);
        t.frame(b);
        auto r = trk::rec(t.settle());
        return r && r->clean;
    };
    CHECK(run([](tc::CarSnap &) {}, 20, false));
    CHECK(!run([](tc::CarSnap &c) { c.track_limit_warnings = 1; }, 20, false));
    CHECK(!run([](tc::CarSnap &c) { c.warnings = 1; }, 20, false));
    CHECK(!run([](tc::CarSnap &c) { c.time_penalty_s = 5.f; }, 20, false));
    CHECK(!run([](tc::CarSnap &c) { c.drive_through = 1; }, 20, false));
    CHECK(!run([](tc::CarSnap &c) { c.stop_go.reset(); }, 20, false));
    CHECK(!run([](tc::CarSnap &) {}, 1, true)); // a 5 km race under Any length is never clean
}

TEST(wet_rules)
{
    auto run = [](std::vector<char> tyres, std::vector<float> wetness) {
        tc::RaceTracker t;
        t.begin(trk::ctx());
        t.frame(trk::snap(1, 0));
        for (size_t i = 0; i < tyres.size(); i++) {
            tc::SessionSnap s = trk::snap(1, int(i + 1));
            s.cars[0].tyre = tyres[i];
            s.wetness = wetness[i];
            t.frame(s);
        }
        t.frame(trk::snap(1, int(tyres.size()), 3));
        auto r = trk::rec(t.settle());
        return r && r->wet;
    };
    CHECK(run({'I', 'I', 'I', 'M', 'M'}, {0, 0, 0, 0, 0}));
    CHECK(run({'I', 'W', 'M', 'M', 'M'}, {0.7f, 0.7f, 0.7f, 0.1f, 0.1f}));
    CHECK(!run({'I', 'I', 'M', 'M', 'M'}, {0.2f, 0.2f, 0.2f, 0.1f, 0.1f}));
    CHECK(tc::is_wet_tyre('I') && tc::is_wet_tyre('W') && !tc::is_wet_tyre('S') && !tc::is_wet_tyre(0));
}

TEST(teammate_rules)
{
    auto run = [](bool has_mate, int my_pos, uint8_t my_status, int mate_pos, uint8_t mate_status) {
        tc::RaceTracker t;
        tc::Context c = trk::ctx();
        if (has_mate)
            c.teammate_vehicle = trk::kMate;
        t.begin(c);
        t.frame(trk::snap(1, 0));
        tc::SessionSnap end = trk::snap(1, 1, my_status);
        end.cars[0].position = my_pos;
        end.cars[1].position = mate_pos;
        end.cars[1].result_status = mate_status;
        t.frame(end);
        auto r = trk::rec(t.settle());
        return r ? r->beat_teammate : '?';
    };
    CHECK(run(true, 3, 3, 4, 4) == 'y');  // you P3, teammate DNF
    CHECK(run(true, 5, 3, 4, 3) == 'n');  // both finished, you behind
    CHECK(run(true, 4, 3, 5, 3) == 'y');  // both finished, you ahead
    CHECK(run(true, 4, 4, 5, 3) == 'n');  // you retired
    CHECK(run(false, 4, 3, 5, 3) == '-'); // no teammate
}

TEST(multiplayer_names)
{
    CHECK(tc::multiplayer_state_name("StateLanLobby"));
    CHECK(tc::multiplayer_state_name("StateOnlineMenu"));
    CHECK(tc::multiplayer_state_name("statemultiplayerhub"));
    CHECK(tc::multiplayer_state_name("StateNetworkJoin"));
    CHECK(!tc::multiplayer_state_name("StateTeamHQUpdate"));
    CHECK(!tc::multiplayer_state_name("StateSession"));
    CHECK(!tc::multiplayer_state_name("StatePlanetSelect")); // "lan" inside a word must not match
}

TEST(not_counted_names)
{
    CHECK(std::string_view(tc::name(tc::NotCounted::other_human)) == "another human-driven car");
    CHECK(std::string_view(tc::name(tc::NotCounted::too_short)) == "shorter than 25% race distance");
}

TEST(missing_lap_reading_is_not_a_crossing)
{
    // C1: one frame without the progress group (lap and position unknown) must not look like a flashback
    tc::RaceTracker t;
    t.begin(trk::ctx());
    t.frame(trk::snap(2, 0));
    t.frame(trk::snap(2, 1)); // lap 1 ends P2
    tc::SessionSnap gap = trk::snap(2, 1);
    gap.cars[0].lap.reset();
    gap.cars[0].position.reset();
    CHECK(!t.frame(gap).has_value());
    CHECK(!t.frame(trk::snap(1, 1)).has_value()); // P1 mid-lap 2: lap 1 stays P2, no lap led
    t.frame(trk::snap(1, 2, 3));
    auto r = trk::rec(t.settle());
    CHECK(r && r->laps == 2 && r->laps_led == 1 && r->lowest_pos == 2);
}

TEST(served_penalty_is_not_clean)
{
    // C2: drive-throughs, stop-gos and time penalties are unserved counts; once seen, the race isn't clean
    auto run = [](auto first, auto second) {
        tc::RaceTracker t;
        t.begin(trk::ctx());
        tc::SessionSnap a = trk::snap(1, 0), b = trk::snap(1, 1), c = trk::snap(1, 1, 3);
        first(a.cars[0]);
        second(b.cars[0]);
        t.frame(a);
        t.frame(b);
        t.frame(c);
        auto r = trk::rec(t.settle());
        return r && r->clean;
    };
    auto none = [](tc::CarSnap &) {};
    CHECK(run(none, none));
    CHECK(!run([](tc::CarSnap &c) { c.drive_through = 1; }, none));
    CHECK(!run([](tc::CarSnap &c) { c.stop_go = 1; }, none));
    CHECK(!run([](tc::CarSnap &c) { c.time_penalty_s = 5.f; }, none));
    CHECK(!run([](tc::CarSnap &c) { c.warnings = 2; }, [](tc::CarSnap &c) { c.warnings = 0; }));
    CHECK(!run(none, [](tc::CarSnap &c) { c.warnings.reset(); })); // a frame without the penalties group: unknown
}

TEST(missing_status_on_last_frame_keeps_result)
{
    // I1: a last frame without the classification group keeps the last real status and position
    tc::RaceTracker t;
    t.begin(trk::ctx());
    trk::drive(t, {1, 1, 1});
    tc::SessionSnap gone = trk::snap(1, 3);
    gone.cars[0].result_status.reset();
    gone.cars[0].position.reset();
    t.frame(gone);
    auto r = trk::rec(t.settle());
    CHECK(r && r->finish_pos == 1 && r->status == tc::Finish::finished);
}

TEST(season_keys)
{
    // I4: a career season is its year; a Grand Prix is its content box; the stock Grand Prix box has no
    // known year, so it doesn't count as a season (it would double-count the stock career's)
    CHECK(tc::season_key(true, 2025, "") == "y2025");
    CHECK(tc::season_key(true, 2017, "swofty.classic-seasons-2017/f1_2017") == "y2017");
    CHECK(tc::season_key(false, 0, "swofty.classic-seasons-2017/f1_2017") == "swofty.classic-seasons-2017/f1_2017");
    CHECK(tc::season_key(false, 0, "").empty());
    CHECK(tc::season_key(true, 0, "pack/x") == "pack/x");
}

TEST(session_type_read_late)
{
    // test 2: the first sample came 0.1 s after session.start with type 0; the race's type arrived later
    tc::RaceTracker t;
    t.begin(trk::ctx());
    tc::SessionSnap early = trk::snap(1, 0);
    early.type = 0;
    t.frame(early);
    t.frame(trk::snap(1, 1, 3));
    CHECK(trk::rec(t.settle()) != nullptr);
}

TEST(simulated_race_not_counted)
{
    // test 3: a race simulated from the menu finishes with no lap driven (counter never moves)
    tc::RaceTracker t;
    t.begin(trk::ctx());
    t.frame(trk::snap(20, 0));
    t.frame(trk::snap(3, 0, 3));
    CHECK(trk::why(t.settle(), tc::NotCounted::not_driven));
}

// Redesign Task 2: restart after the final result, rivals out, and the position a lap from the end.
TEST(restart_after_final_keeps_race)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    trk::drive(t, {1, 1, 1});
    t.mark_final();
    t.restart();
    CHECK(trk::rec(t.settle()) != nullptr);

    tc::RaceTracker u;
    u.begin(trk::ctx());
    trk::drive(u, {1, 1, 1});
    u.restart();
    CHECK(trk::why(u.settle(), tc::NotCounted::restarted));
}

TEST(others_out_counts_dnf_dsq_nc_ret)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    tc::SessionSnap s = trk::snap(1, 0);
    t.frame(s);
    tc::SessionSnap end = trk::snap(1, 1, 3);
    uint8_t st[] = {3, 4, 5, 6, 7, 3};
    end.cars.resize(1);
    for (uint32_t i = 0; i < 6; i++) {
        tc::CarSnap c = trk::car(10 + i, int(i) + 2, 1);
        c.result_status = st[i];
        end.cars.push_back(c);
    }
    t.frame(end);
    auto r = trk::rec(t.settle());
    CHECK(r && r->others_out == 4);
    CHECK(t.others_out() == 4);
}

TEST(others_out_keeps_last_reading)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    tc::SessionSnap a = trk::snap(1, 0);
    a.cars[2].result_status = 4; // the rival retires mid-race
    t.frame(a);
    tc::SessionSnap end = trk::snap(1, 1, 3);
    end.cars[2].result_status.reset(); // no reading on the last frame
    t.frame(end);
    CHECK(t.others_out() == 1);
}

TEST(p_penultimate_is_position_a_lap_from_the_end)
{
    // 5 laps: the counter reaching 5 starts the last lap, so that sample is the position at the end of lap 4
    tc::RaceTracker t;
    t.begin(trk::ctx());
    int pos[] = {1, 1, 2, 1, 3, 1};
    for (int lap = 0; lap <= 5; lap++) {
        tc::SessionSnap s = trk::snap(pos[lap], lap);
        s.total_laps = 5;
        s.track_length_m = 20000.f;
        t.frame(s);
    }
    tc::SessionSnap end = trk::snap(1, 5, 3);
    end.total_laps = 5;
    end.track_length_m = 20000.f;
    t.frame(end);
    auto r = trk::rec(t.settle());
    CHECK(r && r->p_penultimate == 1);

    tc::RaceTracker u;
    u.begin(trk::ctx());
    int pos2[] = {1, 1, 1, 1, 1, 3};
    for (int lap = 0; lap <= 5; lap++) {
        tc::SessionSnap s = trk::snap(pos2[lap], lap);
        s.total_laps = 5;
        s.track_length_m = 20000.f;
        u.frame(s);
    }
    tc::SessionSnap end2 = trk::snap(1, 5, 3);
    end2.total_laps = 5;
    end2.track_length_m = 20000.f;
    u.frame(end2);
    auto q = trk::rec(u.settle());
    CHECK(q && q->p_penultimate == 3);
}

TEST(p_penultimate_unknown_without_sample)
{
    tc::RaceTracker t;
    t.begin(trk::ctx());
    t.frame(trk::snap(1, 0));
    t.frame(trk::snap(1, 0, 3)); // a 1-lap race: the counter never moves
    auto r = trk::rec(t.settle());
    CHECK(!r || r->p_penultimate == 0);
}

// Redesign Task 4: the season a race counts in, by year.
TEST(season_year_career_wins)
{
    CHECK(tc::season_year_for(true, 2008, 2017, "pkg/x", "swofty_f1") == 2008);
}

TEST(season_year_from_package)
{
    CHECK(tc::season_year_for(false, 0, 2012, "pkg/x", "swofty_f1") == 2012);
    CHECK(tc::season_year_for(false, 0, 2012, "pkg/x", "f1_26") == 2012); // the package names its own year
}

TEST(season_year_stock_2026_by_setup_mode)
{
    CHECK(tc::season_year_for(false, 0, std::nullopt, "", "f1_26") == 2026);
}

TEST(season_year_stock_default_2025)
{
    CHECK(tc::season_year_for(false, 0, std::nullopt, "", "swofty_f1") == 2025);
    CHECK(tc::season_year_for(false, 0, std::nullopt, "", "f1") == 2025);
    CHECK(tc::season_year_for(false, 0, std::nullopt, "", "swofty_f1", 2027) == 2027);
}

TEST(season_year_unknown_when_nothing_known)
{
    CHECK(tc::season_year_for(false, 0, std::nullopt, "pkg/x", "swofty_f1") == 0); // a package without a year
    CHECK(tc::season_year_for(false, 0, 0, "pkg/x", "") == 0);
    CHECK(tc::season_year_for(false, 0, std::nullopt, "", "") == 0); // setup mode unreadable
    CHECK(tc::season_year_for(true, 0, std::nullopt, "", "") == 0);
}

TEST(season_key_uses_year_in_gp)
{
    CHECK(tc::season_key(false, 2012, "pkg/x") == "y2012");
    CHECK(tc::season_key(false, 2025, "") == "y2025");
}

TEST(tracker_records_teammate_finish)
{
    auto run = [](bool has_mate, int mate_pos, uint8_t mate_status) {
        tc::RaceTracker t;
        tc::Context c = trk::ctx();
        if (has_mate)
            c.teammate_vehicle = trk::kMate;
        t.begin(c);
        t.frame(trk::snap(1, 0));
        tc::SessionSnap end = trk::snap(1, 1, 3);
        end.cars[0].position = 1;
        end.cars[1].position = mate_pos;
        end.cars[1].result_status = mate_status;
        t.frame(end);
        auto r = trk::rec(t.settle());
        return r ? r->teammate_pos : -1;
    };
    CHECK(run(true, 11, 3) == 11);
    CHECK(run(true, 11, 4) == 99);
    CHECK(run(false, 11, 3) == 0);
}
