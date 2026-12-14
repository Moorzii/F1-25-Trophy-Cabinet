// The unlock cards: one per trophy, queued, each 4.5 s on screen (0.25 s swipe in from the right with an
// ease-out, 4.0 s held, 0.25 s swipe back out). The clock only runs while the card may draw (the race HUD or
// the celebration), so a menu or a replay uses none of it. What hasn't been shown whole when the session ends
// goes to the results popup instead (drain). Also: the result correction at session end.
#pragma once
#include "catalogue.hpp"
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
    };

    void push(std::string_view id) { items_.push_back({id, 0.0}); }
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
            return Shown{items_.front().id, 0.f};
        }
        return Shown{c.id, slide_at(c.t)};
    }

    // Everything not yet shown whole, in order; the queue is left empty.
    std::vector<std::string_view> drain()
    {
        std::vector<std::string_view> out;
        for (const Item &i : items_)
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

} // namespace tc
