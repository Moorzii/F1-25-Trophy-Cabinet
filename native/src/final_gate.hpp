// The final-result gate: the race result is final once every racer is classified (status 3-7: finished, DNF,
// DSQ, not classified, retired) and the player's position and status have held for kHold seconds. A frame
// where the player's position reads 0 (the classification re-sorting) neither fires the gate nor counts as
// a change.
#pragma once
#include <optional>
#include <span>
#include <utility>

namespace tc {

struct GateCar {
    int position = 0;
    int status = 0;
    bool player = false;
};

class FinalGate {
public:
    static constexpr double kHold = 2.0;

    void reset() { *this = FinalGate(); }

    // True exactly once: on the frame the result became final.
    bool feed(std::span<const GateCar> cars, double now_s)
    {
        if (fired_)
            return false;
        const GateCar *me = nullptr;
        bool classified = !cars.empty();
        for (const GateCar &c : cars) {
            if (c.player)
                me = &c;
            if (c.status < 3 || c.status > 7)
                classified = false;
        }
        if (!me || !classified) {
            since_.reset();
            return false;
        }
        if (me->position <= 0)
            return false; // re-sorting: wait for a real reading, keep the clock
        std::pair<int, int> now{me->position, me->status};
        if (!since_ || now != held_) {
            held_ = now;
            since_ = now_s;
            return false;
        }
        if (now_s - *since_ + 1e-9 < kHold)
            return false;
        fired_ = true;
        return true;
    }

    bool fired() const { return fired_; }

private:
    bool fired_ = false;
    std::optional<double> since_;
    std::pair<int, int> held_{0, 0};
};

} // namespace tc
