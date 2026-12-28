// Draws the cabinet over its host screen with swofty/overlay.hpp, as the approved mockup
// (docs/superpowers/specs/2026-12-14-cabinet-mockup-*.png): a header with the totals, the sections on the left, the
// section's cards in the middle and the selected card's details on the right, in the trophy card's palette and the
// game's fonts. Design units are 1920x1080, scaled into the screen's 16:9 area.
#pragma once

#include <swofty/overlay.hpp>

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "cabinet_model.hpp"
#include "card_draw.hpp"

namespace tc {

namespace cabd {

namespace ov = swofty::overlay;

inline constexpr uint32_t kRed = 0xE10600FFu, kSubText = 0xA5ACBAFFu, kDesc = 0xE1E4EBFFu;
inline constexpr uint32_t kPanel = 0x121620F0u, kPanelSoft = 0x1216208Cu, kRow = 0x19212EF4u, kTrack = 0xFFFFFF1Fu;
using namespace cabl; // the layout the mouse shares (cabinet_model.hpp)

struct Frame {
    ov::Paint *p;
    float ox, oy, s;
    std::string_view bold, reg;
    float X(float d) const { return ox + d * s; }
    float Y(float d) const { return oy + d * s; }
    float L(float d) const { return d * s; }
};

inline uint32_t alpha(uint32_t rgba, float a) { return (rgba & 0xFFFFFF00u) | uint32_t(std::clamp(a, 0.f, 1.f) * float(rgba & 255)); }

inline float text(const Frame &F, float x, float y, std::string_view s, float size, uint32_t rgba, bool bold,
                  uint32_t align = ov::align::left)
{
    ov::TextStyle t;
    t.size = size * F.s;
    t.rgba = rgba;
    t.align = align | ov::align::baseline;
    t.font = bold ? F.bold : F.reg;
    ov::text(F.p, F.X(x), F.Y(y), t, s);
    float w = 0, h = 0;
    ov::measure(F.p, t, s, &w, &h);
    return w / F.s;
}

// Text that shrinks to fit `room` design units.
inline void text_fit(const Frame &F, float x, float y, std::string_view s, float size, float room, uint32_t rgba,
                     bool bold, uint32_t align)
{
    ov::TextStyle t;
    t.size = size * F.s;
    t.font = bold ? F.bold : F.reg;
    float w = 0, h = 0;
    ov::measure(F.p, t, s, &w, &h);
    if (w > room * F.s && w > 0)
        size *= room * F.s / w;
    text(F, x, y, s, size, rgba, bold, align);
}

inline void rect(const Frame &F, float x, float y, float w, float h, uint32_t rgba)
{
    ov::rect(F.p, F.X(x), F.Y(y), F.L(w), F.L(h), rgba);
}

inline void bar(const Frame &F, float x, float y, float w, float h, float frac, uint32_t rgba)
{
    rect(F, x, y, w, h, kTrack);
    rect(F, x, y, w * std::clamp(frac, 0.f, 1.f), h, rgba);
}

inline void icon(const Frame &F, std::string_view id, float x, float y, float size, float a, bool loaded)
{
    if (loaded)
        ov::image(F.p, id, F.X(x), F.Y(y), F.L(size), F.L(size), alpha(0xFFFFFFFFu, a));
}

// Word-wraps for the details panel.
inline std::vector<std::string> wrap(const Frame &F, std::string_view s, float size, float room)
{
    ov::TextStyle t;
    t.size = size * F.s;
    t.font = F.reg;
    std::vector<std::string> lines;
    std::string cur;
    size_t i = 0;
    while (i < s.size()) {
        size_t j = s.find(' ', i);
        std::string word(s.substr(i, j == std::string_view::npos ? std::string_view::npos : j - i));
        std::string next = cur.empty() ? word : cur + " " + word;
        float w = 0, h = 0;
        ov::measure(F.p, t, next, &w, &h);
        if (w > room * F.s && !cur.empty()) {
            lines.push_back(cur);
            cur = word;
        } else {
            cur = next;
        }
        if (j == std::string_view::npos)
            break;
        i = j + 1;
    }
    if (!cur.empty())
        lines.push_back(cur);
    return lines;
}

inline void header(const Frame &F, const Cabinet &c)
{
    using namespace ov::align;
    text(F, 96, 128, "TROPHY CABINET", 46, 0xFFFFFFFFu, true);
    text(F, 96, 166, "Your offline achievements, earned on track.", 20, kSubText, false);
    // the total and its label on one line, clear of the top-right corner (another addon's main-menu button can sit
    // there)
    float tw = text(F, 1824, 128, std::to_string(c.unlocked) + " / " + std::to_string(c.total), 46, 0xFFFFFFFFu, true,
                    right);
    text(F, 1824 - tw - 14, 126, "TROPHIES", 18, kSubText, true, right);
    float x = 1150; // bronze, silver, gold, left of the total
    for (Tier t : {Tier::bronze, Tier::silver, Tier::gold}) {
        ov::circle_outline(F.p, F.X(x), F.Y(120), F.L(11), F.L(4), tier_rgba(t));
        text(F, x + 18, 128, std::to_string(c.tier_got[int(t)]) + "/" + std::to_string(c.tier_total[int(t)]), 22,
             0xFFFFFFFFu, true);
        x += 110;
    }
    bar(F, 96, 190, 1728, 4, c.total ? float(c.unlocked) / float(c.total) : 0.f, kRed);
}

inline void sections(const Frame &F, const Cabinet &c, int selected)
{
    using namespace ov::align;
    float y = kSecY;
    for (int i = 0; i < int(c.sections.size()); i++) {
        const CabSection &s = c.sections[i];
        bool sel = i == selected;
        rect(F, 96, y, 340, kSecH, sel ? kRow : kPanelSoft);
        if (sel)
            rect(F, 96, y, 5, kSecH, kRed);
        text(F, 120, y + 30, s.name, 21, sel ? 0xFFFFFFFFu : 0xFFFFFFBFu, true);
        if (s.stats || s.tracks) {
            text(F, 416, y + 30, s.list_text, 17, sel ? 0xFFFFFFFFu : kSubText, false, right);
            rect(F, 120, y + 46, 296, 4, sel ? kRed : 0x9696A0FFu);
        } else {
            text(F, 416, y + 30, std::to_string(s.got) + " / " + std::to_string(s.total), 19,
                 sel ? 0xFFFFFFFFu : kSubText, false, right);
            bar(F, 120, y + 46, 296, 4, s.total ? float(s.got) / float(s.total) : 0.f, sel ? kRed : 0x9696A0FFu);
        }
        y += kSecStep;
    }
}

inline void card(const Frame &F, const CabCard &k, float x, float y, bool seasons, bool focused, bool icon_ok)
{
    using namespace ov::align;
    const float w = kTileW, h = seasons ? kSeasonCardH : kTrophyCardH;
    rect(F, x, y, w, h, k.lit ? kRow : 0x121620BFu);
    if (k.lit)
        rect(F, x, y, w, 4, seasons && k.tier != Tier::gold ? 0xFFFFFFFFu : tier_rgba(k.tier));
    if (seasons) {
        icon(F, k.icon, x + (w - 100) / 2, y + 14, 100, k.lit ? 1.f : 0.55f, icon_ok);
        text(F, x + w / 2, y + 140, k.name, 26, k.lit ? 0xFFFFFFFFu : 0xFFFFFF99u, true, center);
        text(F, x + w / 2, y + 164, k.status, 14, k.tier == Tier::gold && k.lit ? tier_rgba(Tier::gold) : kSubText,
             false, center);
    } else {
        icon(F, k.icon, x + (w - 128) / 2, y + 22, 128, k.lit ? 1.f : 0.55f, icon_ok);
        // a long name wraps onto two lines at its middle space rather than shrinking to a whisper
        ov::TextStyle t;
        t.size = 18 * F.s;
        t.font = F.bold;
        float nw = 0, nh = 0;
        ov::measure(F.p, t, k.name, &nw, &nh);
        size_t sp = k.name.find(' ');
        uint32_t ink = k.lit ? 0xFFFFFFFFu : 0xFFFFFF99u;
        if (nw > (w - 20) * F.s && sp != std::string::npos) {
            size_t mid = k.name.size() / 2, best = sp;
            for (size_t i = 0; i < k.name.size(); i++)
                if (k.name[i] == ' ' && (i > mid ? i - mid : mid - i) < (best > mid ? best - mid : mid - best))
                    best = i;
            text_fit(F, x + w / 2, y + 168, k.name.substr(0, best), 17, w - 20, ink, true, center);
            text_fit(F, x + w / 2, y + 188, k.name.substr(best + 1), 17, w - 20, ink, true, center);
        } else {
            text_fit(F, x + w / 2, y + 180, k.name, 18, w - 20, ink, true, center);
        }
        if (k.frac >= 0 && !k.lit) {
            bar(F, x + 28, y + 196, w - 56, 4, k.frac, 0xC8C8D2FFu);
            text(F, x + w / 2, y + 222, k.status, 15, kSubText, false, center);
        } else {
            text(F, x + w / 2, y + 212, k.status, 15, k.lit ? tier_rgba(k.tier) : kSubText, false, center);
        }
    }
    if (focused)
        ov::rect_outline(F.p, F.X(x - 3), F.Y(y - 3), F.L(w + 6), F.L(h + 6), F.L(3), 0xFFFFFFFFu);
}

// TRACKS: a circuit's tile (approved 1.2 mockup): name, wins big, races and best finish.
inline void track_tile(const Frame &F, const TrackRow &t, float x, float y, bool focused)
{
    using namespace ov::align;
    const float w = kTileW, h = kTrackCardH;
    rect(F, x, y, w, h, kRow);
    rect(F, x, y, w, 3, t.wins ? tier_rgba(Tier::gold) : t.podiums ? 0xFFFFFFE6u : 0x787882E6u);
    text_fit(F, x + w / 2, y + 40, t.name, t.name.size() <= 11 ? 20 : 16, w - 16, 0xFFFFFFFFu, true, center);
    text(F, x + w / 2, y + 104, std::to_string(t.wins), 52, t.wins ? 0xFFFFFFFFu : kSubText, true, center);
    text(F, x + w / 2, y + 128, t.wins == 1 ? "WIN" : "WINS", 15, kSubText, true, center);
    text_fit(F, x + w / 2, y + 156, t.tile_line, 15, w - 16, kSubText, false, center);
    if (focused)
        ov::rect_outline(F.p, F.X(x - 2), F.Y(y - 2), F.L(w + 4), F.L(h + 4), F.L(3), 0xFFFFFFFFu);
}

inline void track_details(const Frame &F, const CabSection &s, int i)
{
    using namespace ov::align;
    const float x = 1340, y = 236, w = 484;
    rect(F, x, y, w, 40, kPanel);
    rect(F, x, y + 40, w, 592, kRow);
    const TrackRow *t = i >= 0 && i < int(s.track_rows.size()) ? &s.track_rows[size_t(i)] : nullptr;
    rect(F, x, y, 5, 632, t && t->wins ? tier_rgba(Tier::gold) : kRed);
    text(F, x + 24, y + 27, "SELECTED TRACK", 18, 0xFFFFFFFFu, false);
    if (!t) {
        float ly = y + 300;
        for (const std::string &line : wrap(F, s.empty_note, 24, w - 80)) {
            text(F, x + w / 2, ly, line, 24, kDesc, false, center);
            ly += 32;
        }
        return;
    }
    text_fit(F, x + w / 2, y + 120, t->name, 50, w - 40, 0xFFFFFFFFu, true, center);
    std::string tag = track_tag(s, i);
    if (!tag.empty())
        text(F, x + w / 2, y + 160, tag, 20, tag == "YOUR BEST TRACK" ? tier_rgba(Tier::gold) : kSubText, true, center);
    const std::pair<const char *, std::string> rows[] = {
        {"RACES", std::to_string(t->races)},
        {"WINS", std::to_string(t->wins)},
        {"PODIUMS", std::to_string(t->podiums)},
        {"BEST FINISH", t->best ? "P" + std::to_string(t->best) : std::string("-")},
        {"POLES", std::to_string(t->poles)},
        {"FASTEST LAPS", std::to_string(t->fastest)}};
    float ry = y + 210;
    for (const auto &[k, v] : rows) {
        text(F, x + 40, ry, k, 18, kSubText, true);
        text(F, x + w - 40, ry, v, 20, 0xFFFFFFFFu, true, right);
        rect(F, x + 40, ry + 12, w - 80, 1, 0xFFFFFF14u);
        ry += 40;
    }
    text(F, x + 40, y + 474, "LAST TIME", 18, kSubText, true);
    text_fit(F, x + 40, y + 504, t->last_time, 20, w - 80, kDesc, false, left);
    if (!t->earned.empty()) {
        text(F, x + 40, y + 552, "EARNED HERE", 18, kSubText, true);
        auto lines = wrap(F, earned_line(*t), 18, w - 80);
        for (size_t k = 0; k < lines.size() && k < 2; k++) // three long names take two lines
            text(F, x + 40, y + 580 + float(k) * 26, lines[k], 18, kDesc, false);
    }
}

inline void grid(const Frame &F, const CabSection &s, const CabNav &n, bool icons_ok)
{
    using namespace ov::align;
    text(F, kGridX, 262, s.name, 26, 0xFFFFFFFFu, true);
    text(F, 1310, 262, s.summary, 18, kSubText, false, right);
    const float h = cabl::card_h(s);
    const int rows = cabl::visible_rows_for(s);
    for (int i = n.top_row * CabNav::kCols; i < int(s.cards.size()); i++) {
        int row = i / CabNav::kCols - n.top_row;
        if (row >= rows)
            break;
        float x = kGridX + float(i % CabNav::kCols) * (kTileW + kTileGap);
        float y = kGridY + float(row) * (h + kRowGap);
        if (s.tracks)
            track_tile(F, s.track_rows[size_t(i)], x, y, i == n.card);
        else
            card(F, s.cards[i], x, y, s.seasons, i == n.card, icons_ok);
    }
    int total_rows = (int(s.cards.size()) + CabNav::kCols - 1) / CabNav::kCols;
    if (n.top_row > 0)
        text(F, kMoreX, kMoreAboveY + 3, "MORE ABOVE  (CLICK)", 15, kSubText, false, center);
    if (n.top_row + rows < total_rows)
        text(F, kMoreX, kMoreBelowY + 6, "MORE BELOW  (CLICK)", 15, kSubText, false, center);
}

inline void details(const Frame &F, const CabSection &s, const CabCard &k, bool icon_ok)
{
    using namespace ov::align;
    const float x = 1340, y = 236, w = 484;
    rect(F, x, y, w, 40, kPanel);
    rect(F, x, y + 40, w, 592, kRow);
    rect(F, x, y, 5, 632, k.lit ? (s.seasons && k.tier != Tier::gold ? 0xFFFFFFFFu : tier_rgba(k.tier)) : 0x5A5A64FFu);
    text(F, x + 24, y + 27, s.seasons ? "SELECTED SEASON" : "SELECTED TROPHY", 18, 0xFFFFFFFFu, false);
    icon(F, k.icon, x + (w - 220) / 2, y + 74, 220, k.lit ? 1.f : 0.55f, icon_ok);
    text_fit(F, x + w / 2, y + 346, k.name, 36, w - 40, 0xFFFFFFFFu, true, center);
    text(F, x + w / 2, y + 382, k.tier_label, 19,
         s.seasons && k.tier != Tier::gold ? 0xFFFFFFFFu : tier_rgba(k.tier), true, center);
    float ly = y + 434;
    for (const std::string &line : wrap(F, k.desc, 22, w - 80)) {
        text(F, x + w / 2, ly, line, 22, kDesc, false, center);
        ly += 30;
    }
    ly += 26;
    if (k.frac >= 0 && !k.lit) {
        bar(F, x + 60, ly - 6, w - 120, 6, k.frac, kRed);
        ly += 30;
    }
    if (!k.line1.empty()) {
        text(F, x + w / 2, ly, k.line1, 20, 0xFFFFFFFFu, false, center);
        ly += 30;
    }
    if (!k.line2.empty())
        text(F, x + w / 2, ly, k.line2, 20, kSubText, false, center);
}

// STATS: number tiles, wide favourite rows and streak tiles, then the selected one in the details panel.
inline void stats_grid(const Frame &F, const CabSection &s, int selected)
{
    using namespace ov::align;
    text(F, kGridX, 262, s.name, 26, 0xFFFFFFFFu, true);
    text(F, 1310, 262, s.summary, 18, kSubText, false, right);
    auto L = cabl::stat_layout(s);
    int i = 0;
    for (size_t g = 0; g < s.groups.size(); g++) {
        const StatGroup &grp = s.groups[g];
        const float hy = L.heads[g];
        text(F, kGridX, hy, grp.name, 18, kSubText, true);
        rect(F, kGridX, hy + 10, 832, 2, 0xFFFFFF1Fu);
        for (const StatLine &ln : grp.lines) {
            const cabl::Rect r = L.rects[size_t(i)];
            rect(F, r.x, r.y, r.w, r.h, kRow);
            if (grp.cols == 4) {
                rect(F, r.x, r.y, r.w, 3, ln.label == "WINS" ? kRed : 0xFFFFFF59u);
                text_fit(F, r.x + r.w / 2, r.y + 54, ln.value, 38, r.w - 16, 0xFFFFFFFFu, true, center);
                text_fit(F, r.x + r.w / 2, r.y + 80, ln.label, 15, r.w - 16, kSubText, true, center);
            } else if (grp.cols == 1) {
                text(F, r.x + 24, r.y + 33, ln.label, 17, kSubText, true);
                text_fit(F, r.x + 630, r.y + 34, ln.value, 24, 400, 0xFFFFFFFFu, true, right);
                text(F, r.x + r.w - 20, r.y + 33, ln.sub, 17, kSubText, false, right);
            } else {
                float vw = text(F, r.x + 24, r.y + 48, ln.value, 34, 0xFFFFFFFFu, true);
                text_fit(F, r.x + 24 + std::max(vw, 36.f) + 22, r.y + 44, ln.label, 16, r.w - vw - 70, kSubText, true, left);
            }
            if (i == selected)
                ov::rect_outline(F.p, F.X(r.x - 2), F.Y(r.y - 2), F.L(r.w + 4), F.L(r.h + 4), F.L(3), 0xFFFFFFFFu);
            i++;
        }
    }
}

inline void stats_details(const Frame &F, const CabSection &s, const StatLine *ln)
{
    using namespace ov::align;
    const float x = 1340, y = 236, w = 484;
    rect(F, x, y, w, 40, kPanel);
    rect(F, x, y + 40, w, 592, kRow);
    rect(F, x, y, 5, 632, kRed);
    text(F, x + 24, y + 27, "SELECTED STAT", 18, 0xFFFFFFFFu, false);
    if (!s.empty_note.empty()) {
        float ly = y + 300;
        for (const std::string &line : wrap(F, s.empty_note, 24, w - 80)) {
            text(F, x + w / 2, ly, line, 24, kDesc, false, center);
            ly += 32;
        }
        return;
    }
    if (!ln)
        return;
    text_fit(F, x + w / 2, y + 250, ln->value, ln->value.size() <= 5 ? 96 : 50, w - 40, 0xFFFFFFFFu, true, center);
    text(F, x + w / 2, y + 310, ln->label, 22, kRed, true, center);
    float ly = y + 380;
    for (const std::string &line : wrap(F, ln->explain, 22, w - 80)) {
        text(F, x + w / 2, ly, line, 22, kDesc, false, center);
        ly += 30;
    }
    ly += 30;
    bool first = true;
    if (!ln->sub.empty() && ln->extra.empty()) {
        text(F, x + w / 2, ly, ln->sub, 20, 0xFFFFFFFFu, false, center);
        return;
    }
    for (const std::string &e : ln->extra) {
        text(F, x + w / 2, ly, e, 20, first ? 0xFFFFFFFFu : kSubText, false, center);
        first = false;
        ly += 30;
    }
}

inline void hints(const Frame &F)
{
    using namespace ov::align;
    // to the left of the host screen's own Back prompt
    float x = 1640;
    for (auto [key, label] : {std::pair<const char *, const char *>{"LB RB  TAB", "SECTION"}, {"ARROWS", "MOVE"}}) {
        float w = text(F, x, 1050, label, 20, 0xFFFFFFFFu, false, right);
        ov::TextStyle t;
        t.size = 15 * F.s;
        t.font = F.bold;
        float kw = 0, kh = 0;
        ov::measure(F.p, t, key, &kw, &kh);
        kw = kw / F.s + 18;
        ov::rect_outline(F.p, F.X(x - w - 12 - kw), F.Y(1029), F.L(kw), F.L(28), F.L(2), 0xFFFFFFE6u);
        text(F, x - w - 12 - kw / 2, 1049, key, 15, 0xFFFFFFFFu, true, center);
        x -= w + kw + 48;
    }
}

} // namespace cabd

// Visible rows of cards for a section, for CabNav::move.
inline int cabinet_visible_rows(const CabSection &s) { return cabl::visible_rows_for(s); }

// The whole cabinet on a sw x sh screen. icons_ok: the icon images are loaded.
inline void draw_cabinet(swofty::overlay::Paint *p, float sw, float sh, const Cabinet &c, const CabNav &n,
                         const CardRes &res, bool icons_ok)
{
    if (c.sections.empty() || sw <= 0 || sh <= 0)
        return;
    cabl::Area a = cabl::area(sw, sh); // the 16:9 area the game draws its menus in
    cabd::Frame F{p, a.ox, a.oy, a.s, res.bold, res.regular.empty() ? res.bold : res.regular};
    int si = std::clamp(n.section_index, 0, int(c.sections.size()) - 1);
    const CabSection &s = c.sections[si];
    // a soft dark wash over the host screen's background, as the game's own panels sit on it
    // (only above the footer: the host screen's own Back prompt stays as the game draws it)
    swofty::overlay::rect(p, 0, 0, sw, F.Y(1000), 0x06080CB4u);
    swofty::overlay::rect(p, 0, F.Y(1000), sw, F.L(10), 0x06080C5Au);
    cabd::header(F, c);
    cabd::sections(F, c, si);
    if (s.stats) {
        cabd::stats_grid(F, s, n.card);
        cabd::stats_details(F, s, stat_at(s, n.card));
    } else if (s.tracks) {
        if (!s.cards.empty())
            cabd::grid(F, s, n, icons_ok);
        else {
            cabd::text(F, cabd::kGridX, 262, s.name, 26, 0xFFFFFFFFu, true);
            cabd::text(F, 1310, 262, s.summary, 18, cabd::kSubText, false, swofty::overlay::align::right);
        }
        cabd::track_details(F, s, s.cards.empty() ? -1 : std::clamp(n.card, 0, int(s.cards.size()) - 1));
    } else if (!s.cards.empty()) {
        int k = std::clamp(n.card, 0, int(s.cards.size()) - 1);
        cabd::grid(F, s, n, icons_ok);
        cabd::details(F, s, s.cards[k], icons_ok);
    } else {
        cabd::text(F, cabd::kGridX, 262, s.name, 26, 0xFFFFFFFFu, true);
        cabd::text(F, cabd::kGridX, 330, s.summary, 20, cabd::kSubText, false);
    }
    cabd::hints(F);
}

} // namespace tc
