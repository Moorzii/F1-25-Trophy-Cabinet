// Derives every trophy from the record files. The records are the source of truth: a trophy is
// unlocked when the history supports it, whatever trophies.csv says.
#pragma once
#include "catalogue.hpp"
#include "records.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace tc {

struct CareerFacts {
    std::vector<std::string> titles; // "world_champion", "giant_killer", "constructors_champion"
};

struct Progress {
    std::string_view id;
    bool unlocked = false;
    int count = 0, target = 0;
    std::string verdict; // "no (grid P14, needs P15 or lower)", "63/100", "yes"
};

// A team's family: the badge key without a trailing season year ("ferrari_2026" -> "ferrari"), so one team
// across seasons is one team.
inline std::string team_family(std::string_view key)
{
    size_t u = key.rfind('_');
    if (u == std::string_view::npos || u + 1 >= key.size() || u == 0)
        return std::string(key);
    for (size_t i = u + 1; i < key.size(); i++)
        if (key[i] < '0' || key[i] > '9')
            return std::string(key);
    return std::string(key.substr(0, u));
}

namespace derive_detail {

inline bool is_win(const RaceRecord &r) { return r.finish_pos == 1 && r.status == Finish::finished; }
inline bool finished(const RaceRecord &r) { return r.status == Finish::finished; }
inline bool every_lap_led(const RaceRecord &r) { return r.laps > 0 && r.laps_led == r.laps; }

inline std::string lower(std::string_view s)
{
    std::string out(s);
    for (char &c : out)
        c = char(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

inline int longest_run(std::span<const RaceRecord> rs, bool (*pred)(const RaceRecord &))
{
    int best = 0, run = 0;
    for (const RaceRecord &r : rs) {
        run = pred(r) ? run + 1 : 0;
        best = std::max(best, run);
    }
    return best;
}

inline std::string yes_no(bool yes, const std::string &why_not) { return yes ? "yes" : "no (" + why_not + ")"; }

} // namespace derive_detail

inline std::array<Progress, 25> derive(std::span<const RaceRecord> all_races, std::span<const LapLed> all_laps,
                                       const CareerFacts &facts, bool include_dev = false)
{
    using namespace derive_detail;
    std::vector<RaceRecord> rs;
    for (const RaceRecord &r : all_races)
        if (include_dev || !r.dev)
            rs.push_back(r);

    int wins = 0, finishes = 0, podiums = 0, fastest = 0, beat = 0, best_grid_win = 0, best_charge = 0, worst_win = 0;
    bool wet_win = false, slam = false, lights = false, clean = false, monaco = false;
    std::set<std::string> tracks, seasons, teams;
    for (const RaceRecord &r : rs) {
        if (finished(r))
            finishes++;
        if (finished(r) && r.finish_pos >= 1 && r.finish_pos <= 3)
            podiums++;
        if (r.fastest_lap)
            fastest++;
        if (r.beat_teammate == 'y')
            beat++;
        if (r.clean)
            clean = true;
        if (finished(r) && r.grid > 0)
            best_charge = std::max(best_charge, r.grid - r.finish_pos);
        if (!is_win(r))
            continue;
        wins++;
        best_grid_win = std::max(best_grid_win, r.grid);
        worst_win = std::max(worst_win, r.lowest_pos);
        wet_win |= r.wet;
        lights |= every_lap_led(r);
        slam |= every_lap_led(r) && r.grid == 1 && r.fastest_lap;
        monaco |= lower(r.track) == "monaco";
        if (!r.track.empty())
            tracks.insert(r.track);
        if (!r.season_key.empty())
            seasons.insert(r.season_key);
        if (!r.team.empty())
            teams.insert(team_family(r.team));
    }
    std::set<std::pair<std::string, int>> led;
    for (const LapLed &l : all_laps)
        if (include_dev || !l.dev)
            led.insert({l.session_id, l.lap});
    int win_run = longest_run(rs, is_win), finish_run = longest_run(rs, finished);
    auto has_title = [&](std::string_view id) {
        return std::find(facts.titles.begin(), facts.titles.end(), id) != facts.titles.end();
    };

    std::array<Progress, 25> out{};
    for (size_t i = 0; i < kTrophies.size(); i++) {
        const Trophy &t = kTrophies[i];
        Progress &p = out[i];
        p.id = t.id;
        p.target = t.target;
        auto counter = [&](int n) {
            p.count = n;
            p.unlocked = n >= t.target;
            p.verdict = std::to_string(n) + "/" + std::to_string(t.target);
        };
        auto flag = [&](bool yes, const std::string &why_not) {
            p.unlocked = yes;
            p.count = yes ? 1 : 0;
            p.verdict = yes_no(yes, why_not);
        };
        std::string_view id = t.id;
        if (id == "maiden_win")
            flag(wins > 0, "no win yet");
        else if (id == "double_digits")
            counter(wins);
        else if (id == "hat_trick")
            flag(win_run >= 3, "best run of wins " + std::to_string(win_run));
        else if (id == "from_the_back")
            flag(best_grid_win >= 15, wins ? "best winning grid slot P" + std::to_string(best_grid_win) + ", needs P15 or lower"
                                           : "no win yet");
        else if (id == "phoenix")
            flag(worst_win >= 10, wins ? "lowest place in a win P" + std::to_string(worst_win) + ", needs P10 or lower"
                                       : "no win yet");
        else if (id == "rain_master")
            flag(wet_win, "no wet win");
        else if (id == "grand_slam")
            flag(slam, "no win from P1 with the fastest lap and every lap led");
        else if (id == "lights_to_flag")
            flag(lights, "no win with every lap led");
        else if (id == "clean_sheet")
            flag(clean, "no clean race of 25% or longer");
        else if (id == "purple_patch")
            counter(fastest);
        else if (id == "monaco_crown")
            flag(monaco, "no win at Monaco");
        else if (id == "globetrotter" || id == "grand_tour")
            counter(int(tracks.size()));
        else if (id == "time_traveller")
            counter(int(seasons.size()));
        else if (id == "centurion")
            counter(finishes);
        else if (id == "podium_collector")
            counter(podiums);
        else if (id == "iron_man")
            flag(finish_run >= 10, "best run of finishes " + std::to_string(finish_run));
        else if (id == "leader_of_the_pack")
            counter(int(led.size()));
        else if (id == "charge")
            flag(best_charge >= 10, "best gain " + std::to_string(best_charge) + " places");
        else if (id == "teammate_destroyer")
            counter(beat);
        else if (id == "journeyman")
            counter(int(teams.size()));
        else if (id == "world_champion" || id == "giant_killer" || id == "constructors_champion")
            flag(has_title(id), "not earned in a career yet");
    }
    // Hall of Fame: every other trophy
    int others = 0;
    for (size_t i = 0; i + 1 < out.size(); i++)
        others += out[i].unlocked;
    Progress &hof = out.back();
    hof.count = others;
    hof.target = 24;
    hof.unlocked = others == 24;
    hof.verdict = std::to_string(others) + "/24";
    return out;
}

inline std::vector<std::string_view> newly_unlocked(const std::array<Progress, 25> &now, std::span<const Unlock> known,
                                                    bool dev = false)
{
    std::vector<std::string_view> fresh;
    for (const Progress &p : now) {
        if (!p.unlocked)
            continue;
        bool seen = std::any_of(known.begin(), known.end(),
                                [&](const Unlock &u) { return u.id == p.id && (dev || !u.dev); });
        if (!seen)
            fresh.push_back(p.id);
    }
    return fresh;
}

} // namespace tc
