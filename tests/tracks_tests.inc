// 1.2: the TRACKS section's model (the track diary).
#include "tracks.hpp"

namespace trk2 {
inline tc::RaceRecord race(std::string track, int finish, int grid = 5, std::string date = "2026-12-14",
                           tc::Finish fin = tc::Finish::finished)
{
    tc::RaceRecord r;
    r.date = date;
    r.track = track;
    r.team = "ferrari_26";
    r.grid = grid;
    r.finish_pos = finish;
    r.status = fin;
    r.laps = 10;
    r.length_km = 100;
    return r;
}
} // namespace trk2

TEST(tracks_group_and_sort_by_races_then_recent)
{
    std::vector<tc::RaceRecord> rs{trk2::race("monza", 3), trk2::race("brazil", 1), trk2::race("monza", 1),
                                   trk2::race("spa", 8), trk2::race("brazil", 2, 1)};
    auto t = tc::build_tracks(rs, {}, false);
    CHECK(t.size() == 3);
    CHECK(t[0].key == "brazil" && t[1].key == "monza" && t[2].key == "spa"); // 2, 2 (brazil latest), 1
    CHECK(t[0].races == 2 && t[0].wins == 1 && t[0].podiums == 2 && t[0].best == 1 && t[0].poles == 1);
    CHECK(t[0].name == "BRAZIL" && t[0].tile_line == "2 RACES   BEST P1");
    CHECK(t[2].tile_line == "1 RACE   BEST P8" && t[2].wins == 0 && t[2].podiums == 0);
}

TEST(tracks_last_time_and_dnf)
{
    auto wet = trk2::race("brazil", 1, 8, "2026-12-17");
    wet.wet = true;
    auto t = tc::build_tracks(std::vector<tc::RaceRecord>{trk2::race("brazil", 4), wet}, {}, false);
    CHECK(t[0].last_time == "P1 from P8 in the wet, 17 DEC 2026");
    auto dnf = trk2::race("spa", 15, 3, "2026-12-18", tc::Finish::dnf);
    auto d = tc::build_tracks(std::vector<tc::RaceRecord>{dnf}, {}, false);
    CHECK(d[0].last_time == "DNF from P3, 18 DEC 2026" && d[0].tile_line == "1 RACE   BEST DNF" && d[0].best == 0);
}

TEST(tracks_earned_here_from_race_sources)
{
    std::vector<tc::Unlock> u{{"rain_master", "2026-12-17", "race:2026-12-17:brazil", false},
                              {"hat_trick", "2026-12-14", "race:2026-12-14:brazil", false},
                              {"maiden_win", "2026-12-13", "race:2026-12-13:suzuka", false},
                              {"grand_slam", "2026-12-17", "race:2026-12-17:brazil", true},
                              {"iron_man", "2026-12-17", "history", false}};
    auto t = tc::build_tracks(std::vector<tc::RaceRecord>{trk2::race("brazil", 1)}, u, false);
    CHECK(t[0].earned.size() == 2 && t[0].earned[0] == "RAIN MASTER" && t[0].earned[1] == "HAT-TRICK");
    CHECK(tc::earned_line(t[0]) == "Rain Master, Hat-Trick");
    tc::TrackRow many;
    many.earned = {"A A", "B", "C", "D", "E"};
    CHECK(tc::earned_line(many) == "A A, B, C +2 more");
}

TEST(tracks_dev_races_only_when_asked)
{
    auto dev = trk2::race("monza", 1);
    dev.dev = true;
    std::vector<tc::RaceRecord> rs{dev, trk2::race("spa", 2)};
    CHECK(tc::build_tracks(rs, {}, false).size() == 1 && tc::build_tracks(rs, {}, true).size() == 2);
    CHECK(tc::build_tracks({}, {}, false).empty());
}

TEST(tracks_best_track_agrees_with_stats_on_a_tie)
{
    // two wins each; aaa was raced last, but bbb was won last: STATS says bbb
    std::vector<tc::RaceRecord> rs{trk2::race("aaa", 1), trk2::race("aaa", 1), trk2::race("bbb", 1),
                                   trk2::race("bbb", 1), trk2::race("aaa", 5)};
    tc::CabSection s;
    s.tracks = true;
    s.track_rows = tc::build_tracks(rs, {}, false);
    CHECK(s.track_rows[0].key == "aaa" && tc::track_tag(s, 0) == "MOST RACED" && tc::track_tag(s, 1) == "YOUR BEST TRACK");
}

TEST(tracks_last_time_without_a_grid_slot)
{
    auto t = tc::build_tracks(std::vector<tc::RaceRecord>{trk2::race("spa", 4, 0)}, {}, false);
    CHECK(t[0].last_time == "P4, 14 DEC 2026");
}
