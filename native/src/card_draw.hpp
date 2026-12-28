// Draws the trophy card with swofty/overlay.hpp, in the look of Teammate Tracker 2.0's Native card (one more block
// of the game's own timing tower): a navy header with "TROPHY UNLOCKED", over a row with the trophy's icon, its
// name in the game's Formula1 TV Bold and its line in Formula1 Display Regular. A bar in the trophy's tier colour
// runs down the left edge. The card swipes in from the right and fades with it.
//
// Text uses the game's own fonts read from the player's install (as Teammate Tracker does); the icon is the
// addon's own PNG (ui/icons/tc_<id>_lit.png), loaded with overlay::load_image.
#pragma once

#include <swofty/overlay.hpp>

#include <algorithm>
#include <cstdint>
#include <string_view>

#include "catalogue.hpp"

namespace tc {

namespace ov = swofty::overlay;

// The card's design size, in design units; the slot box scales it uniformly.
inline constexpr float kCardW = 453, kCardHead = 36, kCardBody = 76, kCardH = kCardHead + kCardBody, kCardBar = 5;
// The default slot: lower right, clear of the celebration's titles (fractions of the screen).
inline constexpr float kSlotX = 0.745f, kSlotY = 0.720f, kSlotW = 0.236f, kSlotH = kSlotW * (kCardH / kCardW) * (16.f / 9.f);

inline constexpr uint32_t kHeadBg = 0x121620F0u, kRowBg = 0x19212EF0u, kWhite = 0xFFFFFFFFu, kSub = 0xA5ACBAFFu;

inline uint32_t tier_rgba(Tier t)
{
    switch (t) {
    case Tier::gold:
        return 0xD9B23AFFu;
    case Tier::silver:
        return 0xC9CED6FFu;
    default:
        return 0xB0763FFFu;
    }
}

struct CardRes {
    std::string_view bold;    // the game's Formula1 TV Bold, empty for the built-in font
    std::string_view regular; // the game's Formula1 Display Regular, empty to use `bold`
    bool icon = false;        // the icon image `icon_id` is loaded
};

struct CardView {
    std::string_view label, name, line, icon_id;
    Tier tier = Tier::bronze;
    float slide = 1; // 0: off-screen to the right .. 1: in place
    std::string_view right; // NEXT UP: the header's right-hand text, "2 TO GO"
    float progress = -1;    // NEXT UP: 0..1 draws a progress bar under the name (and line becomes "8 / 10")
};

namespace card_detail {

inline ov::TextStyle style(std::string_view font, float size, uint32_t rgba, uint32_t align)
{
    ov::TextStyle t;
    t.size = size;
    t.rgba = rgba;
    t.align = align;
    t.font = font;
    return t;
}

// Shrinks the text until it fits the room (a long trophy name, a long line).
inline void fit(ov::Paint *p, ov::TextStyle &t, std::string_view text, float room)
{
    float w = 0, h = 0;
    ov::measure(p, t, text, &w, &h);
    if (w > room && w > 0)
        t.size *= room / w;
}

} // namespace card_detail

// The card in the box (x, y, w, h), at the box's top-left, scaled uniformly to fit it.
inline void draw_trophy_card(ov::Paint *p, float x, float y, float w, float h, const CardView &v, const CardRes &res,
                             float opacity = 1)
{
    using namespace ov::align;
    using card_detail::fit;
    using card_detail::style;
    if (v.slide <= 0)
        return;
    const float s = std::max(0.01f, std::min(w / kCardW, h / kCardH));
    const float slide = std::min(1.f, v.slide);
    const float ox = x + (1 - slide) * kCardW * s; // swipes in from the right
    auto X = [&](float d) { return ox + d * s; };
    auto Y = [&](float d) { return y + d * s; };
    const std::string_view reg = res.regular.empty() ? res.bold : res.regular;

    ov::push_opacity(p, opacity * slide);
    // header
    ov::rect(p, X(0), Y(0), kCardW * s, kCardHead * s, kHeadBg);
    ov::TextStyle head = style(reg, 21 * s, kWhite, left | middle);
    ov::text(p, X(16 + kCardBar), Y(kCardHead / 2), head, v.label);
    if (!v.right.empty()) {
        ov::TextStyle r = style(res.bold, 17 * s, kSub, right | middle);
        ov::text(p, X(kCardW - 16), Y(kCardHead / 2), r, v.right);
    }
    // body
    ov::rect(p, X(0), Y(kCardHead), kCardW * s, kCardBody * s, kRowBg);
    ov::rect(p, X(0), Y(0), kCardBar * s, kCardH * s, tier_rgba(v.tier));
    float tx = 16 + kCardBar;
    if (res.icon) {
        const float icon = 60;
        ov::image(p, v.icon_id, X(tx), Y(kCardHead + (kCardBody - icon) / 2), icon * s, icon * s);
        tx += icon + 14;
    }
    const float room = (kCardW - tx - 14) * s;
    if (v.progress >= 0) { // NEXT UP: name, a progress bar in the tier's colour, then "8 / 10"
        ov::TextStyle name = style(res.bold, 24 * s, kWhite, left | middle);
        fit(p, name, v.name, room);
        ov::text(p, X(tx), Y(kCardHead + 20), name, v.name);
        const float bw = kCardW - tx - 24;
        ov::rect(p, X(tx), Y(kCardHead + 37), bw * s, 6 * s, 0xFFFFFF26u);
        ov::rect(p, X(tx), Y(kCardHead + 37), bw * std::clamp(v.progress, 0.f, 1.f) * s, 6 * s, tier_rgba(v.tier));
        ov::TextStyle l = style(reg, 16 * s, kSub, left | middle);
        ov::text(p, X(tx), Y(kCardHead + 60), l, v.line);
        ov::pop_opacity(p);
        return;
    }
    ov::TextStyle line = style(reg, 18 * s, kSub, left | middle);
    ov::TextStyle fitted = line;
    fit(p, fitted, v.line, room);
    const bool two = fitted.size < 16 * s && v.line.find(' ') != std::string_view::npos;
    ov::TextStyle name = style(res.bold, 26 * s, kWhite, left | middle);
    fit(p, name, v.name, room);
    ov::text(p, X(tx), Y(kCardHead + (two ? 21 : 26)), name, v.name);
    if (!two) {
        ov::text(p, X(tx), Y(kCardHead + 54), fitted, v.line);
    } else {
        // a long line wraps at the space nearest its middle, both halves at one size
        size_t mid = v.line.size() / 2, best = v.line.find(' ');
        for (size_t i = 0; i < v.line.size(); i++)
            if (v.line[i] == ' ' && (i > mid ? i - mid : mid - i) < (best > mid ? best - mid : mid - best))
                best = i;
        std::string_view a = v.line.substr(0, best), b = v.line.substr(best + 1);
        ov::TextStyle l2 = style(reg, 16 * s, kSub, left | middle);
        fit(p, l2, a.size() > b.size() ? a : b, room);
        ov::text(p, X(tx), Y(kCardHead + 45), l2, a);
        ov::text(p, X(tx), Y(kCardHead + 63), l2, b);
    }
    ov::pop_opacity(p);
}

} // namespace tc
