// The text the player sees: the screen's rows and header, the tile, the toast and the popup.
#pragma once
#include "catalogue.hpp"
#include "trophies.hpp"

#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace tc {

inline constexpr const char *kToastTitle = "TROPHY UNLOCKED";
inline constexpr const char *kCardLabel = "TROPHY UNLOCKED";
inline constexpr size_t kPopupCap = 4000;
inline constexpr const char *kDot = "\xC2\xB7";   // U+00B7 middle dot
inline constexpr const char *kDash = "\xE2\x80\x94"; // U+2014 em dash

// "2026-12-12" -> "12 DEC 2026"; "" for anything else.
inline std::string date_text(std::string_view ymd)
{
    static constexpr const char *kMonths[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                              "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
    int y = 0, m = 0, d = 0;
    if (ymd.size() != 10 || ymd[4] != '-' || ymd[7] != '-' || !detail::to_int(ymd.substr(0, 4), y) ||
        !detail::to_int(ymd.substr(5, 2), m) || !detail::to_int(ymd.substr(8, 2), d) || m < 1 || m > 12 || d < 1 ||
        d > 31)
        return "";
    return std::string(ymd.substr(8, 2)) + " " + kMonths[m - 1] + " " + std::string(ymd.substr(0, 4));
}

inline std::string row_value(const Progress &p, std::string_view unlock_date)
{
    if (p.unlocked) {
        std::string d = date_text(unlock_date);
        return d.empty() ? "UNLOCKED" : "UNLOCKED - " + d; // the game font has no middle dot: it drew a box
    }
    if (p.target > 0)
        return std::to_string(p.count) + " / " + std::to_string(p.target);
    return "LOCKED";
}

inline std::string header(int unlocked)
{
    return std::string("TROPHY CABINET ") + kDot + " " + std::to_string(unlocked) + " / 25";
}

inline std::string tile_description(int unlocked) { return std::to_string(unlocked) + " of 25 trophies"; }

// The screen's title, in the generated settings pages' own style: "TROPHY CABINET  14 / 25", the count in
// the page's second-word style.
inline std::string screen_title(int unlocked)
{
    return "TROPHY CABINET  {s:17_regular_uber}" + std::to_string(unlocked) + " / 25{/s}";
}

// The about panel: the count, then the latest unlock, or a nudge before the first.
inline std::string about_text(int unlocked, std::string_view latest_id, std::string_view latest_date)
{
    std::string s = std::to_string(unlocked) + " of 25 trophies unlocked.";
    if (unlocked == 0)
        return s + "\nWin races in Grand Prix, Career, My Team and Instant Race to fill the cabinet.";
    if (const Trophy *t = find_trophy(latest_id)) {
        std::string d = date_text(latest_date);
        s += "\nLatest: " + std::string(t->name) + (d.empty() ? "" : ", " + d) + ".";
    }
    return s;
}

inline std::string toast_detail(std::string_view id)
{
    const Trophy *t = find_trophy(id);
    return t ? std::string(t->name) : std::string();
}

// One line per trophy ("NAME — description"), whole lines only, within cap bytes.
inline std::string popup_body_capped(std::span<const std::string_view> ids, size_t cap)
{
    std::string body;
    for (std::string_view id : ids) {
        const Trophy *t = find_trophy(id);
        if (!t)
            continue;
        std::string line = std::string(t->name) + " " + kDash + " " + std::string(t->description);
        size_t need = body.size() + (body.empty() ? 0 : 1) + line.size();
        if (need > cap)
            break;
        body += (body.empty() ? "" : "\n") + line;
    }
    return body;
}

inline std::pair<std::string, std::string> popup_text(std::span<const std::string_view> ids)
{
    size_t known = 0;
    for (std::string_view id : ids)
        known += find_trophy(id) != nullptr;
    std::string title = known == 1 ? std::string(kToastTitle) : std::to_string(known) + " TROPHIES UNLOCKED";
    return {title, popup_body_capped(ids, kPopupCap)};
}

// The card's name and line for a trophy; empty for an unknown id.
inline std::string card_name(std::string_view id)
{
    const Trophy *t = find_trophy(id);
    return t ? std::string(t->name) : std::string();
}

inline std::string card_line(std::string_view id)
{
    const Trophy *t = find_trophy(id);
    return t ? std::string(t->description) : std::string();
}

} // namespace tc
