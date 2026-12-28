// The cabinet the overlay draws: sections of cards with their details text, built from the trophies' progress, the
// unlocks and the season tiles, and the player's place in it (CabNav). Pure: built on the frame thread, copied to the
// paint thread.
#pragma once
#include "catalogue.hpp"
#include "present.hpp"
#include "records.hpp"
#include "stats.hpp"
#include "tracks.hpp"
#include "trophies.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace tc {

struct CabCard {
    std::string id;     // the trophy id, or "season:<year>"
    std::string name;   // "HAT-TRICK", "2025"
    std::string status; // under the name: the unlock date, "4 / 10", "LOCKED"; seasons: CHAMPION, RACE WON, NOT WON YET
    std::string icon;   // the overlay image id, as loaded: "tc_hat_trick_lit"
    Tier tier = Tier::bronze;
    bool lit = false;
    float frac = -1; // a counter's progress, 0..1; -1: none
    // the details panel
    std::string tier_label; // "SILVER TROPHY", "SEASON CHAMPION", "SEASON"
    std::string desc;
    std::string line1, line2; // "UNLOCKED 14 DEC 2026" / "Earned at Interlagos", or "4 / 10", or "LOCKED"
};

struct CabSection {
    std::string name;
    int got = 0, total = 0;
    std::string summary; // "4 OF 7 UNLOCKED", "6 OF 19 WON, 1 TITLE"
    bool seasons = false;
    std::vector<CabCard> cards;
    // STATS: groups instead of cards; list_text replaces "got / total" in the section list
    bool stats = false;
    std::vector<StatGroup> groups;
    // TRACKS: one row per circuit; cards holds a matching tile per row so the grid, scrolling and clicks are shared
    bool tracks = false;
    std::vector<TrackRow> track_rows;
    std::string list_text, empty_note;
};

// STATS: how many selectable tiles and rows, and the one at a flat index
inline int stat_count(const CabSection &s)
{
    int n = 0;
    for (const auto &g : s.groups)
        n += int(g.lines.size());
    return n;
}
inline const StatLine *stat_at(const CabSection &s, int i)
{
    for (const auto &g : s.groups) {
        if (i < int(g.lines.size()))
            return i >= 0 ? &g.lines[size_t(i)] : nullptr;
        i -= int(g.lines.size());
    }
    return nullptr;
}

struct Cabinet {
    int unlocked = 0, total = int(kTrophyCount);
    std::array<int, 3> tier_got{}, tier_total{}; // by Tier
    std::vector<CabSection> sections;
};

// "race:2026-12-13:silverstone_reverse" -> "Earned at Silverstone Reverse"; nothing for any other source.
inline std::string earned_at(std::string_view source)
{
    if (source.rfind("race:", 0) != 0)
        return "";
    size_t colon = source.find(':', 5);
    if (colon == std::string_view::npos || colon + 1 >= source.size())
        return "";
    std::string track(source.substr(colon + 1));
    bool start = true;
    for (char &ch : track) {
        if (ch == '_' || ch == '-') {
            ch = ' ';
            start = true;
        } else {
            ch = char(start ? std::toupper(static_cast<unsigned char>(ch)) : std::tolower(static_cast<unsigned char>(ch)));
            start = false;
        }
    }
    return "Earned at " + track;
}

namespace cab_detail {

inline const char *tier_word(Tier t) { return t == Tier::gold ? "GOLD" : t == Tier::silver ? "SILVER" : "BRONZE"; }

inline CabCard trophy_card(const Trophy &t, const Progress &p, const Unlock *u)
{
    CabCard c;
    c.id = std::string(t.id);
    c.name = std::string(t.name);
    c.tier = t.tier;
    c.lit = p.unlocked;
    c.icon = "tc_" + c.id + (c.lit ? "_lit" : "_dim");
    c.tier_label = std::string(tier_word(t.tier)) + " TROPHY";
    c.desc = std::string(t.description);
    if (c.lit) {
        std::string d = u ? date_text(u->date) : std::string();
        c.status = d.empty() ? "UNLOCKED" : d;
        c.line1 = d.empty() ? "UNLOCKED" : "UNLOCKED " + d;
        c.line2 = u ? earned_at(u->source) : std::string();
    } else if (t.target > 0) {
        c.status = std::to_string(p.count) + " / " + std::to_string(t.target);
        c.frac = std::clamp(float(p.count) / float(t.target), 0.f, 1.f);
        c.line1 = c.status;
    } else {
        c.status = "LOCKED";
        c.line1 = "LOCKED";
    }
    return c;
}

inline CabCard season_card(const SeasonTile &s)
{
    CabCard c;
    c.id = "season:" + std::to_string(s.year);
    c.name = std::to_string(s.year);
    c.lit = s.won || s.title;
    c.tier = s.title ? Tier::gold : Tier::silver;
    c.icon = s.title ? "tc_season_gold" : c.lit ? "tc_season_lit" : "tc_season_dim";
    c.status = s.title ? "CHAMPION" : c.lit ? "RACE WON" : "NOT WON YET";
    c.tier_label = s.title ? "SEASON CHAMPION" : "SEASON";
    c.desc = "Win a race in this season to light it. Win its drivers' title for gold.";
    c.line1 = s.title ? "DRIVERS' CHAMPION" : c.lit ? "RACE WON" : "NOT WON YET";
    return c;
}

} // namespace cab_detail

// The cabinet for the overlay. preview: every trophy shown unlocked (the dev switch).
inline Cabinet build_cabinet(const std::array<Progress, kTrophyCount> &progress, std::span<const Unlock> unlocks,
                             std::span<const SeasonTile> seasons, bool preview, std::span<const StatGroup> stats = {},
                             int races = 0, std::span<const TrackRow> tracks = {})
{
    static constexpr std::pair<Category, const char *> kOrder[] = {
        {Category::wins, "WINS"},     {Category::perfection, "PERFECTION"}, {Category::places, "PLACES"},
        {Category::milestones, "MILESTONES"}, {Category::rivals, "RIVALS"}, {Category::career, "CAREER"},
        {Category::meta, "HALL OF FAME"}};
    Cabinet c;
    for (const auto &[cat, label] : kOrder) {
        CabSection s;
        s.name = label;
        for (size_t i = 0; i < kTrophyCount; i++) {
            const Trophy &t = kTrophies[i];
            if (t.category != cat)
                continue;
            Progress p = progress[i];
            const Unlock *u = nullptr;
            for (const Unlock &x : unlocks)
                if (!x.dev && x.id == t.id)
                    u = &x;
            // an unlock in trophies.csv stays earned, even when the rules have since grown (Hall of Fame in 1.1)
            bool kept = u && !p.unlocked;
            if (kept)
                p.unlocked = true;
            if (preview && !p.unlocked) {
                p.unlocked = true;
                static const Unlock kPreview{"", "2026-12-13", "race:2026-12-13:interlagos", false};
                u = &kPreview;
            }
            s.cards.push_back(cab_detail::trophy_card(t, p, u));
            if (kept && t.id == "hall_of_fame" && u->date < "2026-12-17") // kept from 1.0, before 1.1's 40 trophies
                s.cards.back().line2 = "EARNED IN 1.0 (30 TROPHIES)";
            s.total++;
            c.tier_total[int(t.tier)]++;
            if (p.unlocked) {
                s.got++;
                c.tier_got[int(t.tier)]++;
            }
        }
        c.unlocked += s.got;
        s.summary = std::to_string(s.got) + " OF " + std::to_string(s.total) + " UNLOCKED";
        c.sections.push_back(std::move(s));
    }
    CabSection ss;
    ss.name = "SEASONS";
    ss.seasons = true;
    int titles = 0;
    for (const SeasonTile &t : seasons) {
        ss.cards.push_back(cab_detail::season_card(t));
        ss.total++;
        ss.got += t.won || t.title;
        titles += t.title;
    }
    if (ss.total == 0)
        ss.summary = "NO SEASONS FOUND";
    else
        ss.summary = std::to_string(ss.got) + " OF " + std::to_string(ss.total) + " WON" +
                     (titles ? ", " + std::to_string(titles) + (titles == 1 ? " TITLE" : " TITLES") : "");
    c.sections.push_back(std::move(ss));
    if (!stats.empty()) {
        CabSection tk;
        tk.name = "TRACKS";
        tk.tracks = true;
        tk.track_rows.assign(tracks.begin(), tracks.end());
        int won_at = 0;
        for (const TrackRow &t : tk.track_rows) {
            CabCard k;
            k.id = t.key;
            k.name = t.name;
            k.status = t.tile_line;
            k.lit = t.wins > 0;
            k.tier = t.wins ? Tier::gold : t.podiums ? Tier::silver : Tier::bronze;
            tk.cards.push_back(std::move(k));
            won_at += t.wins > 0;
        }
        const int n = int(tk.track_rows.size());
        tk.list_text = std::to_string(n) + (n == 1 ? " TRACK" : " TRACKS");
        tk.summary = n ? std::to_string(n) + " RACED, " + std::to_string(won_at) + " WON AT" : "NO RACES YET";
        if (!n)
            tk.empty_note = "Race to start your track diary.";
        c.sections.push_back(std::move(tk));
        CabSection st;
        st.name = "STATS";
        st.stats = true;
        st.groups.assign(stats.begin(), stats.end());
        st.list_text = std::to_string(races) + (races == 1 ? " RACE" : " RACES");
        st.summary = races ? "FROM " + st.list_text : "NO RACES YET";
        if (!races)
            st.empty_note = "Race to start your stats.";
        c.sections.push_back(std::move(st));
    }
    return c;
}

// The player's place: the section, the selected card and the first visible row. Four cards to a row.
// TRACKS: the details panel's tag for a row: the best track (most wins, a tie to the most recent), else the most
// raced (the first row), else nothing.
inline std::string track_tag(const CabSection &s, int i)
{
    if (i < 0 || i >= int(s.track_rows.size()))
        return {};
    int best = -1;
    for (int k = 0; k < int(s.track_rows.size()); k++) {
        const TrackRow &t = s.track_rows[size_t(k)];
        if (t.wins && (best < 0 || t.wins > s.track_rows[size_t(best)].wins ||
                       (t.wins == s.track_rows[size_t(best)].wins && t.last_index > s.track_rows[size_t(best)].last_index)))
            best = k;
    }
    if (i == best)
        return "YOUR BEST TRACK";
    if (i == 0)
        return "MOST RACED";
    return {};
}

struct CabNav {
    static constexpr int kCols = 4;
    int section_index = 0, card = 0, top_row = 0;

    // STATS: move to the nearest tile in that direction (defined after the layout)
    void move_stats(const CabSection &s, int dx, int dy);

    void section(int d, int count)
    {
        if (count <= 0)
            return;
        section_index = ((section_index + d) % count + count) % count;
        card = 0;
        top_row = 0;
    }

    void move(int dx, int dy, int count, int visible_rows)
    {
        if (count <= 0) {
            card = top_row = 0;
            return;
        }
        card = std::clamp(card, 0, count - 1);
        int col = card % kCols, row = card / kCols, last_row = (count - 1) / kCols;
        if (dx) {
            int c2 = std::clamp(col + dx, 0, kCols - 1);
            card = std::min(row * kCols + c2, count - 1);
        }
        if (dy) {
            int r2 = std::clamp(row + dy, 0, last_row);
            card = std::min(r2 * kCols + col, count - 1);
        }
        row = card / kCols;
        visible_rows = std::max(1, visible_rows);
        if (row < top_row)
            top_row = row;
        if (row >= top_row + visible_rows)
            top_row = row - visible_rows + 1;
    }
};

// Whether the cabinet is open: our route opens it, Back or any other named route closes it, and so does a session
// start.
class CabinetOpen {
public:
    static constexpr std::string_view kRoute = "open_trophy_cabinet";
    // Opening runs our route, then the generic sub-routes of a screen change (fe_home's close, our screen's open);
    // those never close it. Back (our screen's back) or any other named route does.
    void route(std::string_view r)
    {
        if (r == kRoute)
            open_ = true;
        else if (r != "open" && r != "open_no_input" && r != "close")
            open_ = false;
    }
    void session_start() { open_ = false; }
    void close() { open_ = false; }
    bool open() const { return open_; }

private:
    bool open_ = false;
};

// ---- layout, shared by the drawing and the mouse (design units: 1920x1080 in the screen's 16:9 area) ----

namespace cabl {
inline constexpr float kSecX = 96, kSecY = 236, kSecW = 340, kSecH = 64, kSecStep = 72;
inline constexpr float kGridX = 470, kGridY = 292, kGridBottom = 868, kTileW = 196, kTileGap = 16;
inline constexpr float kTrophyCardH = 236, kSeasonCardH = 176, kTrackCardH = 172, kRowGap = 20;
inline constexpr float kMoreX = 890, kMoreAboveY = 278, kMoreBelowY = 902; // the scroll markers' centres

inline int rows_for_height(float h) { return std::max(1, int((kGridBottom - kGridY + kRowGap) / (h + kRowGap))); }
inline int visible_rows(bool seasons) { return rows_for_height(seasons ? kSeasonCardH : kTrophyCardH); }
inline float card_h(const CabSection &s) { return s.tracks ? kTrackCardH : s.seasons ? kSeasonCardH : kTrophyCardH; }
inline int visible_rows_for(const CabSection &s) { return rows_for_height(card_h(s)); }

// The 16:9 area the game draws its menus in, and its scale.
struct Area {
    float ox, oy, s;
};
inline Area area(float sw, float sh)
{
    float aw = sw, ah = sh;
    if (sh > 0 && sw / sh > 16.f / 9.f)
        aw = sh * 16.f / 9.f;
    else
        ah = sw * 9.f / 16.f;
    return {(sw - aw) / 2, (sh - ah) / 2, ah / 1080.f};
}
// STATS (approved mockup): group heads, then TOTALS tiles 4 across, FAVOURITES as wide rows, STREAKS 3 across.
struct Rect {
    float x, y, w, h;
};
struct StatLayout {
    std::vector<Rect> rects; // one per line, in flat order
    std::vector<float> heads; // each group's head baseline
};
inline StatLayout stat_layout(const CabSection &s)
{
    StatLayout L;
    float y = 300;
    for (const auto &g : s.groups) {
        L.heads.push_back(y);
        float top = y + 24, bottom = top;
        const int n = int(g.lines.size()), cols = std::max(1, g.cols);
        const float w = cols == 4 ? 196 : cols == 1 ? 832 : (832 - 14 * float(cols - 1)) / float(cols);
        const float h = cols == 4 ? 96 : cols == 1 ? 52 : 70;
        const float sx = w + (cols == 4 ? 16 : 14), sy = h + (cols == 4 ? 12 : 8);
        for (int i = 0; i < n; i++) {
            Rect r{kGridX + float(i % cols) * sx, top + float(i / cols) * sy, w, h};
            L.rects.push_back(r);
            bottom = std::max(bottom, r.y + r.h);
        }
        y = bottom + 40;
    }
    return L;
}
} // namespace cabl

inline void CabNav::move_stats(const CabSection &s, int dx, int dy)
{
    auto L = cabl::stat_layout(s);
    const int n = int(L.rects.size());
    if (n == 0) {
        card = 0;
        return;
    }
    card = std::clamp(card, 0, n - 1);
    const cabl::Rect a = L.rects[size_t(card)];
    const float ax = a.x + a.w / 2, ay = a.y + a.h / 2;
    int best = card;
    float best_d = 1e9f, best_o = 1e9f;
    for (int i = 0; i < n; i++) {
        const cabl::Rect b = L.rects[size_t(i)];
        const float bx = b.x + b.w / 2, by = b.y + b.h / 2;
        float d, o; // distance along the move, and off it
        if (dx) {
            if (std::abs(by - ay) > 1 || (bx - ax) * float(dx) <= 1)
                continue;
            d = std::abs(bx - ax), o = 0;
        } else if (dy) {
            if ((by - ay) * float(dy) <= 1)
                continue;
            d = std::abs(by - ay), o = std::abs(bx - ax);
        } else {
            continue;
        }
        if (d < best_d - 1 || (std::abs(d - best_d) <= 1 && o < best_o)) {
            best = i;
            best_d = d;
            best_o = o;
        }
    }
    card = best;
    top_row = 0;
}

// What the mouse is over.
struct CabHit {
    enum Kind { none, section, card, scroll } kind = none;
    int index = 0; // the section or card index; scroll: -1 up, 1 down
};

inline CabHit cabinet_hit(float sw, float sh, const Cabinet &c, const CabNav &n, float mx, float my)
{
    using namespace cabl;
    CabHit h;
    if (c.sections.empty() || sh <= 0)
        return h;
    Area a = area(sw, sh);
    float x = (mx - a.ox) / a.s, y = (my - a.oy) / a.s;
    for (int i = 0; i < int(c.sections.size()); i++) {
        float sy = kSecY + float(i) * kSecStep;
        if (x >= kSecX && x < kSecX + kSecW && y >= sy && y < sy + kSecH)
            return {CabHit::section, i};
    }
    const CabSection &s = c.sections[std::clamp(n.section_index, 0, int(c.sections.size()) - 1)];
    if (s.stats) {
        auto L = cabl::stat_layout(s);
        for (int i = 0; i < int(L.rects.size()); i++) {
            const cabl::Rect r = L.rects[size_t(i)];
            if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
                return {CabHit::card, i};
        }
        return h;
    }
    const float ch = card_h(s);
    const int rows = visible_rows_for(s), total_rows = (int(s.cards.size()) + CabNav::kCols - 1) / CabNav::kCols;
    for (int i = n.top_row * CabNav::kCols; i < int(s.cards.size()); i++) {
        int row = i / CabNav::kCols - n.top_row;
        if (row >= rows)
            break;
        float cx = kGridX + float(i % CabNav::kCols) * (kTileW + kTileGap), cy = kGridY + float(row) * (ch + kRowGap);
        if (x >= cx && x < cx + kTileW && y >= cy && y < cy + ch)
            return {CabHit::card, i};
    }
    auto near_marker = [&](float my_) { return std::abs(x - kMoreX) < 120 && std::abs(y - my_) < 18; };
    if (n.top_row > 0 && near_marker(kMoreAboveY))
        return {CabHit::scroll, -1};
    if (n.top_row + rows < total_rows && near_marker(kMoreBelowY))
        return {CabHit::scroll, 1};
    return h;
}

// A held key's presses: one when it goes down, then after 0.4 s one every 90 ms (as the overlay repeats the d-pad).
class KeyRepeat {
public:
    bool step(bool down, double now_s)
    {
        if (!down) {
            held_ = false;
            return false;
        }
        if (!held_) {
            held_ = true;
            next_ = now_s + 0.4;
            return true;
        }
        if (now_s + 1e-9 >= next_) {
            next_ = now_s + 0.09;
            return true;
        }
        return false;
    }

private:
    bool held_ = false;
    double next_ = 0;
};

} // namespace tc
