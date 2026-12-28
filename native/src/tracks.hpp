// The TRACKS section (the track diary): your record at each circuit, from the race history. Pure, host-tested.
#pragma once
#include "catalogue.hpp"
#include "present.hpp"
#include "records.hpp"
#include "stats.hpp"
#include "trophies.hpp"

#include <algorithm>
#include <cctype>
#include <span>
#include <string>
#include <vector>

namespace tc {

struct TrackRow {
    std::string key;  // the game's track key: "brazil"
    std::string name; // "BRAZIL"
    int races = 0, wins = 0, podiums = 0, poles = 0, fastest = 0;
    int best = 0;           // best finishing position; 0: never finished there
    size_t last_index = 0;  // the latest race there, for sorting
    size_t last_win = 0;    // the latest win there: breaks a tie for the best track, as STATS does
    std::string tile_line;  // "7 RACES   BEST P1"
    std::string last_time;  // "P1 from P8 in the wet, 17 DEC 2026"
    std::vector<std::string> earned; // trophy names earned in races here, oldest first
};

// "RAIN MASTER" -> "Rain Master", "HAT-TRICK" -> "Hat-Trick"
inline std::string title_words(std::string_view s)
{
    std::string o(s);
    bool start = true;
    for (char &c : o) {
        bool letter = std::isalpha(static_cast<unsigned char>(c)) != 0;
        if (letter)
            c = char(start ? std::toupper(static_cast<unsigned char>(c)) : std::tolower(static_cast<unsigned char>(c)));
        start = !letter && c != '\'';
    }
    return o;
}

inline std::string earned_line(const TrackRow &t)
{
    std::string out;
    size_t shown = std::min<size_t>(t.earned.size(), 3);
    for (size_t i = 0; i < shown; i++)
        out += (i ? ", " : "") + title_words(t.earned[i]);
    if (t.earned.size() > shown)
        out += " +" + std::to_string(t.earned.size() - shown) + " more";
    return out;
}

inline std::vector<TrackRow> build_tracks(std::span<const RaceRecord> races, std::span<const Unlock> unlocks,
                                          bool include_dev)
{
    using derive_detail::finished;
    using derive_detail::is_podium;
    using derive_detail::is_win;
    std::vector<TrackRow> rows;
    auto row_for = [&](const std::string &key) -> TrackRow & {
        for (TrackRow &t : rows)
            if (t.key == key)
                return t;
        rows.push_back({});
        rows.back().key = key;
        rows.back().name = stats_detail::shout(key);
        return rows.back();
    };
    size_t i = 0;
    for (const RaceRecord &r : races) {
        i++;
        if ((r.dev && !include_dev) || r.track.empty())
            continue;
        TrackRow &t = row_for(r.track);
        t.races++;
        t.wins += is_win(r);
        t.podiums += is_podium(r);
        t.poles += r.grid == 1;
        t.fastest += r.fastest_lap;
        if (finished(r) && r.finish_pos > 0 && (t.best == 0 || r.finish_pos < t.best))
            t.best = r.finish_pos;
        t.last_index = i;
        if (is_win(r))
            t.last_win = i;
        std::string result = finished(r) ? "P" + std::to_string(r.finish_pos) : "DNF";
        t.last_time = result + (r.grid > 0 ? " from P" + std::to_string(r.grid) : std::string()) + (r.wet ? " in the wet" : "") + ", " +
                      date_text(r.date);
    }
    for (TrackRow &t : rows) {
        t.tile_line = std::to_string(t.races) + (t.races == 1 ? " RACE" : " RACES") + "   BEST " +
                      (t.best ? "P" + std::to_string(t.best) : std::string("DNF"));
        for (const Unlock &u : unlocks) {
            if (u.dev && !include_dev)
                continue;
            std::string_view src = u.source;
            if (src.size() > t.key.size() + 1 && src.starts_with("race:") && src.ends_with(":" + t.key))
                if (const Trophy *tr = find_trophy(u.id))
                    t.earned.push_back(std::string(tr->name));
        }
    }
    std::stable_sort(rows.begin(), rows.end(), [](const TrackRow &a, const TrackRow &b) {
        return a.races != b.races ? a.races > b.races : a.last_index > b.last_index;
    });
    return rows;
}

} // namespace tc
