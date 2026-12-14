// The cabinet the overlay draws: sections of cards with their details text, built from the trophies' progress, the
// unlocks and the season tiles, and the player's place in it (CabNav). Pure: built on the frame thread, copied to the
// paint thread.
#pragma once
#include "catalogue.hpp"
#include "present.hpp"
#include "records.hpp"
#include "trophies.hpp"

#include <algorithm>
#include <array>
#include <cctype>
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
};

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
                             std::span<const SeasonTile> seasons, bool preview)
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
            if (preview && !p.unlocked) {
                p.unlocked = true;
                static const Unlock kPreview{"", "2026-12-13", "race:2026-12-13:interlagos", false};
                u = &kPreview;
            }
            s.cards.push_back(cab_detail::trophy_card(t, p, u));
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
    return c;
}

// The player's place: the section, the selected card and the first visible row. Four cards to a row.
struct CabNav {
    static constexpr int kCols = 4;
    int section_index = 0, card = 0, top_row = 0;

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

} // namespace tc
