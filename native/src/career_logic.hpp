// Career titles: World Champion, Giant Killer and Constructors' Champion, and the careers/<key>.txt file
// that keeps each season's starting constructors' order and the titles already counted.
#pragma once
#include "records.hpp"
#include "trophies.hpp"

#include <optional>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace tc {

struct SeasonStart {
    int season_index = 0;
    std::vector<uint32_t> team_order; // team stat ids, the season-start constructors' order
};

struct TitleCheck {
    bool complete = false;
    bool player_p1_drivers = false, player_p1_constructors = false;
    uint32_t player_team = 0;
    int rounds = 0;
    int season_index = 0;
    bool my_team = false;
};

struct CareerFile {
    std::vector<SeasonStart> starts;
    std::vector<std::pair<int, std::string>> titles; // season index, trophy id
    std::vector<std::pair<int, int>> years;          // season index, year, from title lines that carry one
    size_t skipped = 0;
    const SeasonStart *start_for(int season) const
    {
        for (const SeasonStart &s : starts)
            if (s.season_index == season)
                return &s;
        return nullptr;
    }
};

// Distinct rounds (date + track) of one career season that counted, dev rows excluded.
inline int counted_rounds(std::span<const RaceRecord> races, std::string_view career_key, int season_index)
{
    std::set<std::string> rounds;
    for (const RaceRecord &r : races)
        if (!r.dev && r.career_key == career_key && r.season_index == season_index)
            rounds.insert(r.date + "|" + r.track);
    return int(rounds.size());
}

inline std::vector<std::string> titles_earned(const TitleCheck &c, const std::optional<SeasonStart> &start,
                                              int counted, std::string *why)
{
    std::vector<std::string> out;
    std::string reasons;
    auto note = [&](const std::string &s) { reasons += (reasons.empty() ? "" : "; ") + s; };
    if (!c.complete)
        note("season not complete");
    else if (!c.player_p1_drivers && !(c.my_team && c.player_p1_constructors))
        note("no title");
    else if (counted * 2 < c.rounds)
        note("counted " + std::to_string(counted) + " of " + std::to_string(c.rounds) + " rounds, needs " +
             std::to_string((c.rounds + 1) / 2));
    else {
        if (c.player_p1_drivers) {
            out.push_back("world_champion");
            if (!start || start->season_index != c.season_index)
                note("no season-start snapshot");
            else {
                const auto &o = start->team_order;
                size_t at = 0;
                while (at < o.size() && o[at] != c.player_team)
                    at++;
                if (at < o.size() && o.size() >= 3 && at >= o.size() - 3)
                    out.push_back("giant_killer");
                else
                    note("team started the season P" + std::to_string(at + 1) + " of " + std::to_string(o.size()));
            }
        }
        if (c.my_team && c.player_p1_constructors)
            out.push_back("constructors_champion");
    }
    if (why)
        *why = reasons;
    return out;
}

inline std::string season_start_line(const SeasonStart &s)
{
    std::string line = "start," + std::to_string(s.season_index) + ",";
    for (size_t i = 0; i < s.team_order.size(); i++)
        line += (i ? ";" : "") + std::to_string(s.team_order[i]);
    return line;
}

inline std::optional<SeasonStart> season_start_from_line(std::string_view line)
{
    auto f = detail::split(detail::trim_cr(line));
    SeasonStart s;
    if (f.size() != 3 || f[0] != "start" || !detail::to_int(f[1], s.season_index) || f[2].empty())
        return std::nullopt;
    std::string_view rest = f[2];
    while (!rest.empty()) {
        size_t semi = rest.find(';');
        std::string_view tok = rest.substr(0, semi);
        int v = 0;
        if (!detail::to_int(tok, v) || v < 0)
            return std::nullopt;
        s.team_order.push_back(uint32_t(v));
        if (semi == std::string_view::npos)
            break;
        rest.remove_prefix(semi + 1);
    }
    return s;
}

// "title,<season>,<id>[,<year>]": lines from before the season tiles have no year.
inline std::string title_line(int season_index, std::string_view id, int year = 0)
{
    std::string s = "title," + std::to_string(season_index) + "," + detail::clean(id);
    if (year > 0)
        s += "," + std::to_string(year);
    return s;
}

inline CareerFile load_career(std::string_view text)
{
    CareerFile f;
    auto lines = detail::load<std::string>(text, [](std::string_view l) { return std::optional<std::string>(l); });
    for (const std::string &l : lines.rows) {
        if (auto s = season_start_from_line(l)) {
            f.starts.push_back(*s);
            continue;
        }
        auto parts = detail::split(l);
        int season = 0, year = 0;
        bool ok = (parts.size() == 3 || parts.size() == 4) && parts[0] == "title" && detail::to_int(parts[1], season) &&
                  !parts[2].empty() && (parts.size() == 3 || (detail::to_int(parts[3], year) && year > 0));
        if (!ok) {
            f.skipped++;
            continue;
        }
        f.titles.emplace_back(season, std::string(parts[2]));
        if (year > 0)
            f.years.emplace_back(season, year);
    }
    return f;
}

// The career's drivers' titles with their years: the year a title line carries, else the year of that
// season's races, else 0.
inline std::vector<CareerFacts::DriverTitle> driver_titles(std::string_view career_key, const CareerFile &f,
                                                           std::span<const RaceRecord> races)
{
    std::vector<CareerFacts::DriverTitle> out;
    for (const auto &[season, id] : f.titles) {
        if (id != "world_champion")
            continue;
        int year = 0;
        for (const auto &[s, y] : f.years)
            if (s == season)
                year = y;
        for (const RaceRecord &r : races)
            if (!year && r.career_key == career_key && r.season_index == season && r.season_year > 0)
                year = r.season_year;
        out.push_back({std::string(career_key), season, year});
    }
    return out;
}

} // namespace tc
