// The unlock cards: one per trophy, queued, each 4.5 s on screen (0.25 s swipe in from the right with an
// ease-out, 4.0 s held, 0.25 s swipe back out). The clock only runs while the card may draw (the race HUD or
// the celebration), so a menu or a replay uses none of it. What hasn't been shown whole when the session ends
// goes to the results popup instead (drain). Also: the result correction at session end.
#pragma once
#include "catalogue.hpp"
#include "final_gate.hpp"
#include "race_tracker.hpp"
#include "trophies.hpp"

#include <algorithm>
#include <array>
#include <deque>
#include <optional>
#include <string_view>
#include <vector>

namespace tc {

class CardQueue {
public:
    static constexpr double kIn = 0.25, kHold = 4.0, kOut = 0.25, kTotal = kIn + kHold + kOut;

    struct Shown {
        std::string_view id;
        float slide; // 0: off-screen to the right .. 1: in place
        bool next = false; // the NEXT UP card, not an unlock
    };

    void push(std::string_view id) { items_.push_back({id, 0.0, false}); }
    // The NEXT UP card: the trophy closest to done. Never handed to the popup.
    void push_next(std::string_view id) { items_.push_back({id, 0.0, true}); }
    void drop_next()
    {
        items_.erase(std::remove_if(items_.begin(), items_.end(), [](const Item &i) { return i.next; }), items_.end());
    }
    bool empty() const { return items_.empty(); }
    size_t size() const { return items_.size(); }

    std::optional<Shown> tick(double dt_s, bool may_draw)
    {
        if (!may_draw || items_.empty())
            return std::nullopt;
        Item &c = items_.front();
        c.t += std::max(0.0, dt_s);
        if (c.t >= kTotal - 1e-9) {
            items_.pop_front(); // shown whole; the next one starts from its first frame
            if (items_.empty())
                return std::nullopt;
            return Shown{items_.front().id, 0.f, items_.front().next};
        }
        return Shown{c.id, slide_at(c.t), c.next};
    }

    // Takes a trophy out of the queue, on screen or waiting (a result correction took it away).
    void remove(std::string_view id)
    {
        items_.erase(std::remove_if(items_.begin(), items_.end(), [&](const Item &i) { return i.id == id; }),
                     items_.end());
    }

    // Everything not yet shown whole, in order; the queue is left empty.
    std::vector<std::string_view> drain()
    {
        std::vector<std::string_view> out;
        for (const Item &i : items_)
            if (!i.next)
                out.push_back(i.id);
        items_.clear();
        return out;
    }

    static float slide_at(double t)
    {
        if (t < kIn) {
            double x = 1.0 - t / kIn;
            return float(1.0 - x * x * x); // ease-out
        }
        if (t <= kIn + kHold)
            return 1.f;
        double x = std::min(1.0, (t - kIn - kHold) / kOut);
        return float(1.0 - x * x * x); // ease-in on the way out
    }

private:
    struct Item {
        std::string_view id;
        double t;
        bool next;
    };
    std::deque<Item> items_;
};

// The correction at session end: what the final result unlocked that the result at the end doesn't
// (revoked), and the reverse (added).
struct Revision {
    std::vector<std::string_view> revoked, added;
};

inline Revision revise(const std::array<Progress, kTrophyCount> &at_final, const std::array<Progress, kTrophyCount> &at_end)
{
    Revision r;
    for (size_t i = 0; i < kTrophyCount; i++) {
        if (at_final[i].unlocked && !at_end[i].unlocked)
            r.revoked.push_back(at_final[i].id);
        else if (!at_final[i].unlocked && at_end[i].unlocked)
            r.added.push_back(at_end[i].id);
    }
    return r;
}

// Of the revoked ids, the ones this race unlocked (a stored unlock whose source is this race). A trophy stored from
// anywhere else, such as a Hall of Fame earned in 1.0 under the old rules, is never taken back by a correction.
inline std::vector<std::string_view> revocable(std::span<const std::string_view> revoked, std::span<const Unlock> stored,
                                               std::string_view source)
{
    std::vector<std::string_view> out;
    for (std::string_view id : revoked)
        if (std::any_of(stored.begin(), stored.end(), [&](const Unlock &u) { return u.id == id && u.source == source; }))
            out.push_back(id);
    return out;
}

// The card draws over the race HUD or the celebration cutscene after the flag, never over a menu, the pause menu
// or a replay (the live state's hud_hidden_by bits: 1 menu, 2 cutscene, 4 replay, 16 paused).
inline bool card_may_draw(bool hud_visible, uint8_t hidden_by)
{
    if (hidden_by & (1 | 4 | 16))
        return false;
    return hud_visible || (hidden_by & 2);
}

// The gate's input from a frame: every racer, with its status and position. A racer whose status wasn't read
// this frame makes the whole frame unusable (none). An unread position is 0 (the classification re-sorting).
inline std::optional<std::vector<GateCar>> gate_cars(const SessionSnap &s)
{
    std::vector<GateCar> out;
    for (const CarSnap &c : s.cars) {
        if (!c.racer)
            continue;
        if (!c.result_status)
            return std::nullopt;
        out.push_back({c.position.value_or(0), int(*c.result_status), s.player >= 0 && c.vehicle == uint32_t(s.player)});
    }
    return out;
}

} // namespace tc
