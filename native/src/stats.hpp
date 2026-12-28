// The STATS section: totals, favourites and best streaks, from the race history. Pure, host-tested.
#pragma once
#include "present.hpp"
#include "records.hpp"
#include "trophies.hpp"

#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace tc {

struct StatLine {
    std::string label;              // "WINS", "BEST TRACK"
    std::string value;              // "17", "INTERLAGOS", "-"
    std::string sub;                // a favourite's count: "5 WINS"
    std::string explain;            // one sentence for the details panel
    std::vector<std::string> extra; // up to two more lines for the details panel
};

struct StatGroup {
    std::string name; // "TOTALS", "FAVOURITES", "BEST STREAKS"
    int cols = 1;     // how many across the cabinet draws them
    std::vector<StatLine> lines;
};

inline std::string thousands(long long n)
{
    std::string d = std::to_string(n < 0 ? -n : n), out;
    for (size_t i = 0; i < d.size(); i++) {
        if (i && (d.size() - i) % 3 == 0)
            out += ',';
        out += d[i];
    }
    return n < 0 ? "-" + out : out;
}

namespace stats_detail {

inline std::string shout(std::string_view key) // "red_bull" -> "RED BULL"
{
    std::string o(key);
    for (char &c : o)
        c = c == '_' || c == '-' ? ' ' : char(std::toupper(static_cast<unsigned char>(c)));
    return o;
}

inline std::string title(std::string_view key) // "red_bull" -> "Red Bull"
{
    std::string o(key);
    bool start = true;
    for (char &c : o) {
        if (c == '_' || c == '-') {
            c = ' ';
            start = true;
        } else {
            c = char(start ? std::toupper(static_cast<unsigned char>(c)) : std::tolower(static_cast<unsigned char>(c)));
            start = false;
        }
    }
    return o;
}

// The team families the game keys under another name than the one it shows.
inline std::string team_key_shown(const std::string &family)
{
    return family == "alphatauri" ? "racing_bulls" : family == "gm_cadillac" ? "cadillac" : family;
}

inline std::string plural(int n, const char *one, const char *many)
{
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

// The key with the highest count; a tie goes to the one seen most recently (latest index).
struct Tally {
    std::map<std::string, std::pair<int, size_t>> n; // key -> (count, last index)
    void add(const std::string &k, size_t at)
    {
        if (k.empty())
            return;
        auto &e = n[k];
        e.first++;
        e.second = at;
    }
    // best (or runner-up when skip is set): key, count
    std::pair<std::string, int> top(const std::string &skip = {}) const
    {
        std::string best;
        int bc = 0;
        size_t bi = 0;
        for (const auto &[k, e] : n) {
            if (k == skip)
                continue;
            if (e.first > bc || (e.first == bc && e.second > bi)) {
                best = k;
                bc = e.first;
                bi = e.second;
            }
        }
        return {best, bc};
    }
};

inline std::string pct(int part, int whole) { return std::to_string(whole ? int(std::lround(100.0 * part / whole)) : 0) + "%"; }

} // namespace stats_detail

inline int stats_race_count(std::span<const RaceRecord> races, bool include_dev)
{
    int n = 0;
    for (const RaceRecord &r : races)
        n += include_dev || !r.dev;
    return n;
}

inline std::vector<StatGroup> build_stats(std::span<const RaceRecord> all, std::span<const LapLed> all_laps, bool include_dev)
{
    using namespace stats_detail;
    using namespace derive_detail;
    std::vector<RaceRecord> rs;
    for (const RaceRecord &r : all)
        if (include_dev || !r.dev)
            rs.push_back(r);
    std::set<std::pair<std::string, int>> led;
    for (const LapLed &l : all_laps)
        if (include_dev || !l.dev)
            led.insert({l.session_id, l.lap});

    int races = int(rs.size()), wins = 0, podiums = 0, poles = 0, fastest = 0, wet_wins = 0;
    double km = 0;
    Tally raced, won_at, team_wins;
    std::map<std::string, int> track_races;
    const RaceRecord *latest_win = nullptr;
    for (size_t i = 0; i < rs.size(); i++) {
        const RaceRecord &r = rs[i];
        if (finished(r))
            km += r.length_km;
        poles += r.grid == 1;
        fastest += r.fastest_lap;
        podiums += is_podium(r);
        raced.add(r.track, i);
        track_races[r.track]++;
        if (!is_win(r))
            continue;
        wins++;
        wet_wins += r.wet;
        won_at.add(r.track, i);
        team_wins.add(team_family(r.team), i);
        latest_win = &r;
    }
    const bool none = races == 0;
    auto num = [&](long long n) { return none ? std::string("-") : thousands(n); };

    StatGroup totals{"TOTALS", 4, {}};
    totals.lines.push_back({"RACES", num(races), "", "Races counted: offline, single player, finished or not.", {}});
    StatLine w{"WINS", num(wins), "", "Races you won, from " + std::to_string(races) + " started.", {}};
    if (wins) {
        w.extra.push_back(pct(wins, races) + " WIN RATE");
        w.extra.push_back("Latest: " + title(latest_win->track) + ", " + date_text(latest_win->date));
    }
    totals.lines.push_back(std::move(w));
    StatLine p{"PODIUMS", num(podiums), "", "Races you finished in the top three.", {}};
    if (podiums)
        p.extra.push_back(pct(podiums, races) + " PODIUM RATE");
    totals.lines.push_back(std::move(p));
    totals.lines.push_back({"POLES", num(poles), "", "Races you started from P1 on the grid.", {}});
    totals.lines.push_back({"LAPS LED", num(long(led.size())), "", "Laps you completed in the lead.", {}});
    totals.lines.push_back({"FASTEST LAPS", num(fastest), "", "Races where you set the fastest lap.", {}});
    totals.lines.push_back({"WET WINS", num(wet_wins), "", "Wins in wet races.", {}});
    totals.lines.push_back({"KM DRIVEN", num(std::llround(km)), "", "Race distance of the counted races you finished.", {}});

    StatGroup favs{"FAVOURITES", 1, {}};
    auto [most, most_n] = raced.top();
    favs.lines.push_back({"MOST RACED", most.empty() ? "-" : shout(most), most.empty() ? "" : plural(most_n, "RACE", "RACES"),
                          "The circuit you have raced most.", {}});
    auto [best, best_n] = won_at.top();
    StatLine bt{"BEST TRACK", best.empty() ? "-" : shout(best), best.empty() ? "" : plural(best_n, "WIN", "WINS"),
                "The circuit where you have won the most.", {}};
    if (!best.empty()) {
        bt.extra.push_back(plural(best_n, "WIN", "WINS") + " FROM " + plural(track_races[best], "RACE", "RACES"));
        auto [next, next_n] = won_at.top(best);
        if (!next.empty())
            bt.extra.push_back("Next best: " + title(next) + ", " + std::to_string(next_n) + (next_n == 1 ? " win" : " wins"));
    }
    favs.lines.push_back(std::move(bt));
    auto [team, team_n] = team_wins.top();
    StatLine tm{"BEST TEAM", team.empty() ? "-" : shout(team_key_shown(team)), team.empty() ? "" : plural(team_n, "WIN", "WINS"),
                "The team you have won the most with, across seasons.", {}};
    if (!team.empty()) {
        auto [next, next_n] = team_wins.top(team);
        if (!next.empty())
            tm.extra.push_back("Next best: " + title(team_key_shown(next)) + ", " + std::to_string(next_n) + (next_n == 1 ? " win" : " wins"));
    }
    favs.lines.push_back(std::move(tm));

    StatGroup streaks{"BEST STREAKS", 3, {}};
    streaks.lines.push_back({"WINS IN A ROW", num(longest_run(rs, is_win)), "", "Your longest run of wins.", {}});
    streaks.lines.push_back({"PODIUMS IN A ROW", num(longest_run(rs, is_podium)), "", "Your longest run of podiums.", {}});
    streaks.lines.push_back(
        {"FINISHES IN A ROW", num(longest_run(rs, finished)), "", "Your longest run of races finished.", {}});
    return {std::move(totals), std::move(favs), std::move(streaks)};
}

} // namespace tc
