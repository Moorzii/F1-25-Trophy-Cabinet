// Redesign Task 2: the final-result gate.
#include "final_gate.hpp"

namespace fg {
inline std::vector<tc::GateCar> field(int my_pos, int my_status, int ai_status = 3)
{
    return {{my_pos, my_status, true}, {2, ai_status, false}, {3, 4, false}};
}
} // namespace fg

TEST(gate_waits_for_whole_field)
{
    tc::FinalGate g;
    bool fired = false;
    for (double t = 0; t <= 5.0; t += 0.1)
        fired |= g.feed(fg::field(1, 3, 2), t);
    CHECK(!fired && !g.fired());
}

TEST(gate_fires_after_two_stable_seconds)
{
    tc::FinalGate g;
    CHECK(!g.feed(fg::field(1, 3), 0.0));
    CHECK(!g.feed(fg::field(1, 3), 1.9));
    CHECK(g.feed(fg::field(1, 3), 2.0));
    CHECK(g.fired());
    CHECK(!g.feed(fg::field(1, 3), 2.5)); // exactly once
}

TEST(gate_restarts_clock_when_player_changes)
{
    tc::FinalGate g;
    CHECK(!g.feed(fg::field(1, 3), 0.0));
    CHECK(!g.feed(fg::field(1, 3), 1.0));
    CHECK(!g.feed(fg::field(2, 3), 1.5)); // a late penalty moves you back
    CHECK(!g.feed(fg::field(2, 3), 3.4));
    CHECK(g.feed(fg::field(2, 3), 3.5));
}

TEST(gate_restarts_clock_when_field_unclassified_again)
{
    tc::FinalGate g;
    CHECK(!g.feed(fg::field(1, 3), 0.0));
    CHECK(!g.feed(fg::field(1, 3, 2), 1.0));
    CHECK(!g.feed(fg::field(1, 3), 1.5));
    CHECK(!g.feed(fg::field(1, 3), 3.4));
    CHECK(g.feed(fg::field(1, 3), 3.5));
}

TEST(gate_ignores_zero_position_frames)
{
    tc::FinalGate g;
    CHECK(!g.feed(fg::field(1, 3), 0.0));
    CHECK(!g.feed(fg::field(0, 3), 1.0)); // the classification re-sorting
    CHECK(g.feed(fg::field(1, 3), 2.0));
}

TEST(gate_never_fires_on_zero_position)
{
    tc::FinalGate g;
    bool fired = false;
    for (double t = 0; t <= 5.0; t += 0.5)
        fired |= g.feed(fg::field(0, 3), t);
    CHECK(!fired);
}

TEST(gate_reset_starts_over)
{
    tc::FinalGate g;
    g.feed(fg::field(1, 3), 0.0);
    g.feed(fg::field(1, 3), 2.0);
    g.reset();
    CHECK(!g.fired());
    CHECK(!g.feed(fg::field(1, 3), 10.0));
    CHECK(g.feed(fg::field(1, 3), 12.0));
}
