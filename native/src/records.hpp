// The record files: races.csv, laps_led.csv and trophies.csv. Comma-separated, no quoting: free-text
// fields are sanitised on write. A line that doesn't parse is skipped and counted, never fatal.
#pragma once
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace tc {

enum class Mode : char { gp = 'g', driver = 'd', my_team = 'm' };
enum class Finish : uint8_t { finished = 3, dnf = 4, dsq = 5, nc = 6, retired = 7 };

struct RaceRecord {
    int version = 3; // 1: 21 fields; 2: adds others_out and p_penultimate; 3: adds teammate_pos
    bool dev = false;
    std::string date; // YYYY-MM-DD
    Mode mode = Mode::gp;
    std::string career_key;
    int season_index = -1; // -1: none
    int season_year = 0;   // 0: none
    std::string season_key; // y<year> in a career, else the content id, else "stock"
    std::string track, team;
    int grid = 0, finish_pos = 0;
    Finish status = Finish::finished;
    int laps = 0, laps_led = 0;
    bool fastest_lap = false, wet = false, clean = false;
    char beat_teammate = '-'; // 'y', 'n' or '-'
    int lowest_pos = 0;
    float length_km = 0;
    int others_out = -1;  // rivals who didn't finish (DNF, DSQ, NC, retired); -1: unknown (version 1)
    int p_penultimate = 0; // your position at the end of the second-to-last lap; 0: unknown
    int teammate_pos = 0;  // where your teammate finished; 99: didn't finish; 0: unknown or no teammate
};

struct LapLed {
    bool dev = false;
    std::string date;
    std::string session_id;
    int lap = 0;
};

struct Unlock {
    std::string id, date, source; // source: "race:<date>:<track>", "career" or "history"
    bool dev = false;
};

template <class T> struct Loaded {
    std::vector<T> rows;
    size_t skipped = 0;
};

namespace detail {

inline std::string clean(std::string_view s)
{
    std::string out(s);
    for (char &c : out)
        if (c == ',' || c == '\r' || c == '\n')
            c = '_';
    return out;
}

inline std::vector<std::string_view> split(std::string_view line)
{
    std::vector<std::string_view> f;
    size_t start = 0;
    for (size_t i = 0; i <= line.size(); i++)
        if (i == line.size() || line[i] == ',') {
            f.push_back(line.substr(start, i - start));
            start = i + 1;
        }
    return f;
}

inline bool to_int(std::string_view s, int &out)
{
    if (s.empty())
        return false;
    auto r = std::from_chars(s.data(), s.data() + s.size(), out);
    return r.ec == std::errc() && r.ptr == s.data() + s.size();
}

inline bool to_flag(std::string_view s, bool &out)
{
    if (s == "y" || s == "n") {
        out = s == "y";
        return true;
    }
    return false;
}

inline std::string_view trim_cr(std::string_view s)
{
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n'))
        s.remove_suffix(1);
    return s;
}

template <class T, class F> Loaded<T> load(std::string_view text, F parse)
{
    Loaded<T> out;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find('\n', start);
        std::string_view line = trim_cr(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
        if (!line.empty()) {
            if (auto v = parse(line))
                out.rows.push_back(std::move(*v));
            else
                out.skipped++;
        }
        if (end == std::string_view::npos)
            break;
        start = end + 1;
    }
    return out;
}

} // namespace detail

// True when text ends in a cut-off line: the next append must start on a new line, or it joins the fragment.
inline bool needs_newline(std::string_view text) { return !text.empty() && text.back() != '\n'; }

inline std::string to_line(const RaceRecord &r)
{
    // std::to_chars ignores the C locale, so "66.7" never becomes "66,7" (which would add a field)
    char len[32];
    auto res = std::to_chars(len, len + sizeof len - 1, r.length_km, std::chars_format::fixed, 1);
    *res.ptr = 0;
    std::string s = std::string("3") + ',' + (r.dev ? 'y' : 'n') + ',' + detail::clean(r.date) + ',' +
                    char(r.mode) + ',' + detail::clean(r.career_key) + ',' + std::to_string(r.season_index) + ',' +
                    std::to_string(r.season_year) + ',' + detail::clean(r.season_key) + ',' + detail::clean(r.track) +
                    ',' + detail::clean(r.team) + ',' + std::to_string(r.grid) + ',' + std::to_string(r.finish_pos) +
                    ',' + std::to_string(int(r.status)) + ',' + std::to_string(r.laps) + ',' +
                    std::to_string(r.laps_led) + ',' + (r.fastest_lap ? 'y' : 'n') + ',' + (r.wet ? 'y' : 'n') + ',' +
                    (r.clean ? 'y' : 'n') + ',' + r.beat_teammate + ',' + std::to_string(r.lowest_pos) + ',' + len + ',' +
                    std::to_string(r.others_out) + ',' + std::to_string(r.p_penultimate) + ',' + std::to_string(r.teammate_pos);
    return s;
}

inline std::optional<RaceRecord> race_from_line(std::string_view line)
{
    auto f = detail::split(detail::trim_cr(line));
    RaceRecord r;
    int status = 0;
    if (f.empty() || !detail::to_int(f[0], r.version) || (r.version == 1 && f.size() != 21) ||
        (r.version == 2 && f.size() != 23) || (r.version == 3 && f.size() != 24) ||
        (r.version < 1 || r.version > 3) || !detail::to_flag(f[1], r.dev) ||
        f[2].size() != 10)
        return std::nullopt;
    r.date = f[2];
    if (f[3].size() != 1 || (f[3][0] != 'g' && f[3][0] != 'd' && f[3][0] != 'm'))
        return std::nullopt;
    r.mode = Mode(f[3][0]);
    r.career_key = f[4];
    if (!detail::to_int(f[5], r.season_index) || !detail::to_int(f[6], r.season_year))
        return std::nullopt;
    r.season_key = f[7];
    r.track = f[8];
    r.team = f[9];
    if (!detail::to_int(f[10], r.grid) || !detail::to_int(f[11], r.finish_pos) || !detail::to_int(f[12], status) ||
        status < 3 || status > 7 || !detail::to_int(f[13], r.laps) || !detail::to_int(f[14], r.laps_led) ||
        !detail::to_flag(f[15], r.fastest_lap) || !detail::to_flag(f[16], r.wet) || !detail::to_flag(f[17], r.clean))
        return std::nullopt;
    r.status = Finish(status);
    if (f[18].size() != 1 || (f[18][0] != 'y' && f[18][0] != 'n' && f[18][0] != '-'))
        return std::nullopt;
    r.beat_teammate = f[18][0];
    if (!detail::to_int(f[19], r.lowest_pos) || f[20].empty())
        return std::nullopt;
    auto res = std::from_chars(f[20].data(), f[20].data() + f[20].size(), r.length_km);
    if (res.ec != std::errc() || res.ptr != f[20].data() + f[20].size())
        return std::nullopt;
    if (r.version == 1) {
        r.others_out = -1;
        r.p_penultimate = 0;
    } else if (!detail::to_int(f[21], r.others_out) || !detail::to_int(f[22], r.p_penultimate) || r.others_out < -1 ||
               r.p_penultimate < 0)
        return std::nullopt;
    r.teammate_pos = 0;
    if (r.version == 3 && (!detail::to_int(f[23], r.teammate_pos) || r.teammate_pos < 0 || r.teammate_pos > 99))
        return std::nullopt;
    return r;
}

inline std::string to_line(const LapLed &l)
{
    return std::string(l.dev ? "y" : "n") + ',' + detail::clean(l.date) + ',' + detail::clean(l.session_id) + ',' +
           std::to_string(l.lap);
}

inline std::optional<LapLed> lap_from_line(std::string_view line)
{
    auto f = detail::split(detail::trim_cr(line));
    LapLed l;
    if (f.size() != 4 || !detail::to_flag(f[0], l.dev) || f[1].size() != 10 || f[2].empty() ||
        !detail::to_int(f[3], l.lap))
        return std::nullopt;
    l.date = f[1];
    l.session_id = f[2];
    return l;
}

inline std::string to_line(const Unlock &u)
{
    return detail::clean(u.id) + ',' + detail::clean(u.date) + ',' + detail::clean(u.source) + ',' + (u.dev ? 'y' : 'n');
}

inline std::optional<Unlock> unlock_from_line(std::string_view line)
{
    auto f = detail::split(detail::trim_cr(line));
    Unlock u;
    if (f.size() != 4 || f[0].empty() || f[1].size() != 10 || !detail::to_flag(f[3], u.dev))
        return std::nullopt;
    u.id = f[0];
    u.date = f[1];
    u.source = f[2];
    return u;
}

// True when a trophies.csv line is an unlock of exactly this id.
inline bool unlock_line_matches(std::string_view line, std::string_view id)
{
    std::string_view l = detail::trim_cr(line);
    return l.size() > id.size() && l.substr(0, id.size()) == id && l[id.size()] == ',';
}

// trophies.csv without any line for this id (a result correction took the trophy away); every other line is
// kept as it was, cut-off last line included.
inline std::string without_unlock(std::string_view file, std::string_view id)
{
    std::string out;
    size_t start = 0;
    while (start < file.size()) {
        size_t end = file.find('\n', start);
        std::string_view line = file.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start + 1);
        if (!unlock_line_matches(line, id))
            out += line;
        if (end == std::string_view::npos)
            break;
        start = end + 1;
    }
    return out;
}

inline Loaded<RaceRecord> load_races(std::string_view text) { return detail::load<RaceRecord>(text, race_from_line); }
inline Loaded<LapLed> load_laps(std::string_view text) { return detail::load<LapLed>(text, lap_from_line); }
inline Loaded<Unlock> load_unlocks(std::string_view text) { return detail::load<Unlock>(text, unlock_from_line); }

} // namespace tc
