// Derives every trophy from the record files. The records are the source of truth: a trophy is
// unlocked when the history supports it, whatever trophies.csv says.
#pragma once
#include "catalogue.hpp"
#include "records.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <cctype>
#include <map>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace tc {

struct CareerFacts {
    std::vector<std::string> titles; // "world_champion", "giant_killer", "constructors_champion"
    struct DriverTitle {
        std::string career_key;
        int season_index = 0;
        int year = 0; // 0: unknown
    };
    std::vector<DriverTitle> driver_titles; // every drivers' title, for Back to Back and the gold season tiles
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

// A stock team's home race (Hometown Hero). Families and tracks are the game's own keys, compared
// case-insensitively; anything not in the table has no home race.
inline bool home_race(std::string_view family, std::string_view track)
{
    auto low = [](std::string_view v) {
        std::string o(v);
        for (char &c : o)
            c = char(std::tolower(static_cast<unsigned char>(c)));
        return o;
    };
    static constexpr std::pair<std::string_view, std::string_view> kHome[] = {
        {"ferrari", "monza"},          {"ferrari", "imola"},         {"mclaren", "silverstone"},
        {"williams", "silverstone"},   {"mercedes", "silverstone"},  {"aston_martin", "silverstone"},
        {"red_bull", "silverstone"},   {"alpine", "silverstone"},    {"racing_bulls", "imola"},
        {"alphatauri", "imola"},       {"gm_cadillac", "austin"}, // the game's own keys for Racing Bulls and Cadillac
       
        {"haas", "austin"},            {"cadillac", "austin"}};
    std::string f = low(family), t = low(track);
    // the same circuit under the game's other naming style (some tracks go by place, "brazil", "melbourne")
    if (t == "texas" || t == "cota" || t == "usa")
        t = "austin";
    else if (t == "great_britain" || t == "britain")
        t = "silverstone";
    else if (t == "italy")
        t = "monza";
    for (const auto &[fam, trk] : kHome)
        if (f == fam && t == trk)
            return true;
    return false;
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

inline bool is_podium(const RaceRecord &r) { return finished(r) && r.finish_pos >= 1 && r.finish_pos <= 3; }
inline bool clean_finish(const RaceRecord &r) { return finished(r) && r.clean; }

inline std::string yes_no(bool yes, const std::string &why_not) { return yes ? "yes" : "no (" + why_not + ")"; }

} // namespace derive_detail

inline std::array<Progress, kTrophyCount> derive(std::span<const RaceRecord> all_races, std::span<const LapLed> all_laps,
                                       const CareerFacts &facts, bool include_dev = false)
{
    using namespace derive_detail;
    std::vector<RaceRecord> rs;
    for (const RaceRecord &r : all_races)
        if (include_dev || !r.dev)
            rs.push_back(r);

    int wins = 0, finishes = 0, podiums = 0, fastest = 0, beat = 0, best_grid_win = 0, best_charge = 0, worst_win = 0;
    bool wet_win = false, slam = false, lights = false, clean = false, monaco = false;
    bool survivor = false, last_lap = false, rookie = false, hometown = false, comeback = false, marathon = false,
         lone_wolf = false;
    int pole_wins = 0, wet_wins = 0;
    std::map<std::string, int> family_wins;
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
        if (finished(r) && r.others_out >= 5)
            survivor = true;
        if (finished(r) && r.length_km >= 300.f)
            marathon = true;
        if (!is_win(r))
            continue;
        wins++;
        best_grid_win = std::max(best_grid_win, r.grid);
        worst_win = std::max(worst_win, r.lowest_pos);
        wet_win |= r.wet;
        lights |= every_lap_led(r);
        slam |= every_lap_led(r) && r.grid == 1 && r.fastest_lap;
        monaco |= lower(r.track) == "monaco";
        last_lap |= r.p_penultimate >= 2;
        pole_wins += r.grid == 1;
        wet_wins += r.wet;
        comeback |= r.lowest_pos >= 20;
        lone_wolf |= r.teammate_pos > 10;
        hometown |= home_race(team_family(r.team), r.track);
        if (!r.team.empty())
            family_wins[team_family(r.team)]++;
        rookie |= r.mode != Mode::gp && !r.career_key.empty() && r.season_index == 0;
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
    int podium_run = longest_run(rs, is_podium), clean_run = longest_run(rs, clean_finish);
    int best_family = 0;
    for (const auto &[fam, n] : family_wins)
        best_family = std::max(best_family, n);
    auto has_title = [&](std::string_view id) {
        return std::find(facts.titles.begin(), facts.titles.end(), id) != facts.titles.end();
    };
    bool back_to_back = false;
    for (const auto &a : facts.driver_titles)
        for (const auto &b : facts.driver_titles)
            back_to_back |= a.career_key == b.career_key && b.season_index == a.season_index + 1;

    std::array<Progress, kTrophyCount> out{};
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
        else if (id == "double_digits" || id == "half_century")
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
        else if (id == "pole_sitter")
            counter(pole_wins);
        else if (id == "unstoppable")
            flag(win_run >= 5, "best run of wins " + std::to_string(win_run));
        else if (id == "storm_chaser")
            counter(wet_wins);
        else if (id == "clean_streak")
            flag(clean_run >= 5, "best run of clean finishes " + std::to_string(clean_run));
        else if (id == "hometown_hero")
            flag(hometown, "no win at your team's home race");
        else if (id == "podium_run")
            flag(podium_run >= 5, "best run of podiums " + std::to_string(podium_run));
        else if (id == "comeback_kid")
            flag(comeback, wins ? "lowest place in a win P" + std::to_string(worst_win) + ", needs P20 or lower"
                                : "no win yet");
        else if (id == "marathon_man")
            flag(marathon, "no finished race of 300 km or more");
        else if (id == "lone_wolf")
            flag(lone_wolf, "no win with your teammate outside the top 10");
        else if (id == "loyalty")
            counter(best_family);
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
        else if (id == "survivor")
            flag(survivor, "no finish with five or more rivals out");
        else if (id == "last_lap_hero")
            flag(last_lap, "no win from P2 or lower with one lap to go");
        else if (id == "rookie_sensation")
            flag(rookie, "no win in a career's first season");
        else if (id == "back_to_back")
            flag(back_to_back, "no drivers' titles in consecutive seasons");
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
    constexpr int kOthers = int(kTrophyCount) - 1;
    hof.target = kOthers;
    hof.unlocked = others == kOthers;
    hof.verdict = std::to_string(others) + "/" + std::to_string(kOthers);
    return out;
}

// Hall of Fame is due when every other trophy is derived from the history or kept in trophies.csv (a dev unlock
// counts only in a dev run), and Hall of Fame itself isn't kept yet. The derived rule alone misses a trophy that is
// kept but no longer derivable (a race that failed to save, a career file gone).
inline bool hall_of_fame_due(const std::array<Progress, kTrophyCount> &progress, std::span<const Unlock> kept, bool dev)
{
    auto is_kept = [&](std::string_view id) {
        return std::any_of(kept.begin(), kept.end(), [&](const Unlock &u) { return u.id == id && (dev || !u.dev); });
    };
    if (is_kept("hall_of_fame"))
        return false;
    for (const Progress &p : progress)
        if (p.id != "hall_of_fame" && !p.unlocked && !is_kept(p.id))
            return false;
    return true;
}

// After a correction: the Hall of Fame this race (source) unlocked no longer has every other trophy behind it.
inline bool hall_of_fame_lost(const std::array<Progress, kTrophyCount> &progress, std::span<const Unlock> kept,
                              std::string_view source, bool dev)
{
    std::vector<Unlock> others;
    bool from_here = false;
    for (const Unlock &u : kept) {
        if (u.id != "hall_of_fame")
            others.push_back(u);
        else if (u.source == source)
            from_here = true;
    }
    return from_here && !hall_of_fame_due(progress, others, dev);
}

// NEXT UP: the counter trophy closest to done (highest count/target, started and not unlocked); a tie goes to the
// fewest to go, then catalogue order.
struct NextUp {
    std::string_view id;
    int count = 0, target = 0;
    std::string to_go; // "2 TO GO"
};

inline std::optional<NextUp> next_up(const std::array<Progress, kTrophyCount> &progress,
                                     std::span<const Unlock> kept = {}, bool dev = false)
{
    const Progress *best = nullptr;
    for (const Progress &p : progress) {
        if (p.unlocked || p.target <= 0 || p.count <= 0 || p.count >= p.target || p.id == "hall_of_fame")
            continue; // Hall of Fame's own count leaves out kept trophies
        if (std::any_of(kept.begin(), kept.end(), [&](const Unlock &u) { return u.id == p.id && (dev || !u.dev); }))
            continue;
        if (!best) {
            best = &p;
            continue;
        }
        // compare count/target without floating point: p.count * best.target vs best.count * p.target
        long long a = (long long)p.count * best->target, b = (long long)best->count * p.target;
        if (a > b || (a == b && p.target - p.count < best->target - best->count))
            best = &p;
    }
    if (!best)
        return std::nullopt;
    return NextUp{best->id, best->count, best->target, std::to_string(best->target - best->count) + " TO GO"};
}

inline std::vector<std::string_view> newly_unlocked(const std::array<Progress, kTrophyCount> &now, std::span<const Unlock> known,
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

// ---- season tiles -----------------------------------------------------------------------------------------

struct SeasonTile {
    int year = 0;
    bool won = false;   // a race win in that season
    bool title = false; // a drivers' title in that season
};

// One tile per season: every installed year, plus any year a record or a title carries (a season that was won
// stays, even once its pack is gone). Unique, newest first. Season tiles don't count towards Hall of Fame.
inline std::vector<SeasonTile> season_tiles(std::span<const RaceRecord> races, const CareerFacts &facts,
                                            std::span<const int> installed_years, bool include_dev = false)
{
    std::set<int, std::greater<int>> years, won, titled;
    for (int y : installed_years)
        if (y > 0)
            years.insert(y);
    for (const RaceRecord &r : races) {
        if ((r.dev && !include_dev) || r.season_year <= 0)
            continue;
        if (derive_detail::is_win(r)) {
            years.insert(r.season_year);
            won.insert(r.season_year);
        }
    }
    for (const auto &t : facts.driver_titles)
        if (t.year > 0) {
            years.insert(t.year);
            titled.insert(t.year);
        }
    std::vector<SeasonTile> out;
    for (int y : years)
        out.push_back({y, won.count(y) > 0 || titled.count(y) > 0, titled.count(y) > 0});
    return out;
}

inline constexpr size_t kSeasonSlots = 24;

struct SeasonSlots {
    std::array<std::optional<SeasonTile>, kSeasonSlots> slots{};
    int more = 0;  // seasons past the slots
    int won = 0;   // seasons won, all of them
    int total = 0; // seasons, all of them
};

inline SeasonSlots slots_for(std::span<const SeasonTile> tiles)
{
    SeasonSlots s;
    s.total = int(tiles.size());
    for (size_t i = 0; i < tiles.size(); i++) {
        s.won += tiles[i].won;
        if (i < kSeasonSlots)
            s.slots[i] = tiles[i];
    }
    s.more = std::max(0, s.total - int(kSeasonSlots));
    return s;
}

} // namespace tc
