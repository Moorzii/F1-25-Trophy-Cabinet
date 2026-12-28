// Redesign Task 6: the unlock card queue and the result correction.
#include "card_queue.hpp"

TEST(card_slides_in_over_250ms)
{
    tc::CardQueue q;
    q.push("maiden_win");
    auto a = q.tick(0.0, true);
    CHECK(a && a->id == "maiden_win" && a->slide == 0.f);
    auto b = q.tick(0.125, true);
    CHECK(b && b->slide > 0.5f && b->slide < 1.f); // ease-out: past half way at half time
    auto c = q.tick(0.125, true);
    CHECK(c && c->slide == 1.f);
}

TEST(card_holds_then_leaves_at_4_5s)
{
    tc::CardQueue q;
    q.push("maiden_win");
    q.tick(0.0, true);
    auto held = q.tick(4.0, true); // t = 4.0: still in place
    CHECK(held && held->slide == 1.f);
    auto leaving = q.tick(0.375, true); // t = 4.375: half way out
    CHECK(leaving && leaving->slide > 0.f && leaving->slide < 1.f);
    auto gone = q.tick(0.125, true); // t = 4.5
    CHECK(!gone && q.empty());
}

TEST(cards_queue_one_after_another)
{
    tc::CardQueue q;
    q.push("maiden_win");
    q.push("survivor");
    q.tick(0.0, true);
    auto first = q.tick(2.0, true);
    CHECK(first && first->id == "maiden_win");
    auto second = q.tick(2.5, true); // the first is done at 4.5
    CHECK(second && second->id == "survivor" && second->slide == 0.f);
    q.tick(4.5, true);
    CHECK(q.empty());
}

TEST(card_clock_holds_when_may_not_draw)
{
    tc::CardQueue q;
    q.push("maiden_win");
    q.tick(1.0, true);
    CHECK(!q.tick(60.0, false)); // a menu: nothing drawn, nothing used up
    auto back = q.tick(0.0, true);
    CHECK(back && back->id == "maiden_win" && back->slide == 1.f);
}

TEST(card_flush_to_popup_when_session_leaves_before_final)
{
    tc::CardQueue q;
    q.push("maiden_win");
    q.push("survivor");
    auto left = q.drain();
    CHECK(left.size() == 2 && left[0] == "maiden_win" && left[1] == "survivor");
    CHECK(q.empty() && q.drain().empty());
}

TEST(drain_skips_card_already_fully_shown)
{
    tc::CardQueue q;
    q.push("maiden_win");
    q.push("survivor");
    q.tick(0.0, true);
    q.tick(4.6, true); // the first has been shown whole; the second has just started
    auto left = q.drain();
    CHECK(left.size() == 1 && left[0] == "survivor");
}

TEST(drain_keeps_card_cut_short)
{
    tc::CardQueue q;
    q.push("maiden_win");
    q.tick(1.0, true); // on screen, but not for long
    auto left = q.drain();
    CHECK(left.size() == 1 && left[0] == "maiden_win");
}

namespace cq {
inline std::array<tc::Progress, tc::kTrophyCount> board(std::initializer_list<std::string_view> unlocked)
{
    std::array<tc::Progress, tc::kTrophyCount> b{};
    for (size_t i = 0; i < tc::kTrophyCount; i++) {
        b[i].id = tc::kTrophies[i].id;
        for (std::string_view u : unlocked)
            b[i].unlocked |= u == b[i].id;
    }
    return b;
}
} // namespace cq

TEST(correction_revokes_unlock_that_no_longer_holds)
{
    auto r = tc::revise(cq::board({"maiden_win", "survivor"}), cq::board({"maiden_win"}));
    CHECK(r.revoked.size() == 1 && r.revoked[0] == "survivor" && r.added.empty());
}

TEST(correction_adds_unlock_earned_late)
{
    auto r = tc::revise(cq::board({"maiden_win"}), cq::board({"maiden_win", "clean_sheet"}));
    CHECK(r.added.size() == 1 && r.added[0] == "clean_sheet" && r.revoked.empty());
    CHECK(tc::revise(cq::board({"maiden_win"}), cq::board({"maiden_win"})).added.empty());
}

// Task 8: when the card may draw, and the gate's input from a frame.
TEST(card_draws_on_hud_or_celebration_only)
{
    CHECK(tc::card_may_draw(true, 0));
    CHECK(tc::card_may_draw(false, 2));       // the celebration cutscene
    CHECK(!tc::card_may_draw(false, 0));      // hidden for no known reason
    CHECK(!tc::card_may_draw(false, 1));      // a menu
    CHECK(!tc::card_may_draw(false, 2 | 4));  // a replay of the cutscene
    CHECK(!tc::card_may_draw(false, 2 | 16)); // paused
    CHECK(!tc::card_may_draw(true, 4));       // a replay with its HUD up
}

TEST(gate_cars_from_racers_with_a_status_reading)
{
    tc::SessionSnap s;
    s.player = 0;
    tc::CarSnap me, ai, parked;
    me.vehicle = 0, me.racer = true, me.player = true, me.position = 1, me.result_status = 3;
    ai.vehicle = 1, ai.racer = true, ai.position = 2, ai.result_status = 4;
    parked.vehicle = 2, parked.racer = false; // not in the race: ignored
    s.cars = {me, ai, parked};
    auto g = tc::gate_cars(s);
    CHECK(g && g->size() == 2 && (*g)[0].player && (*g)[0].position == 1 && (*g)[0].status == 3 && (*g)[1].status == 4);
    s.cars[1].result_status.reset(); // a racer without a reading this frame: skip the frame
    CHECK(!tc::gate_cars(s));
    s.cars[1].result_status = 4;
    s.cars[0].position.reset(); // the player's position unread: position 0 (re-sorting)
    auto h = tc::gate_cars(s);
    CHECK(h && (*h)[0].position == 0);
}

// Final review: a revoked trophy leaves the queue.
TEST(card_remove_drops_queued_trophy)
{
    tc::CardQueue q;
    q.push("maiden_win");
    q.push("survivor");
    q.push("clean_sheet");
    q.tick(1.0, true); // maiden_win on screen
    q.remove("survivor");
    q.remove("maiden_win"); // the one on screen goes too
    auto left = q.drain();
    CHECK(left.size() == 1 && left[0] == "clean_sheet");
}

// 1.1 final review: a correction only takes back what this race unlocked (a 1.0 Hall of Fame stays)
TEST(correction_keeps_unlocks_from_elsewhere)
{
    std::vector<tc::Unlock> stored{{"hall_of_fame", "2026-12-10", "race:2026-12-10:monza", false},
                                   {"marathon_man", "2026-12-20", "race:2026-12-20:spa", false},
                                   {"maiden_win", "2026-12-20", "history", true}};
    std::vector<std::string_view> revoked{"marathon_man", "hall_of_fame", "maiden_win", "podium_run"};
    auto keep = tc::revocable(revoked, stored, "race:2026-12-20:spa");
    // hall_of_fame: stored from another race; maiden_win: only a dev unlock, from history; podium_run: not stored
    CHECK(keep.size() == 1 && keep[0] == "marathon_man");
}

// 1.2: NEXT UP is marked on the queue item, so it can't be mistaken for an unlock of the same trophy
TEST(next_up_item_is_not_an_unlock_card)
{
    tc::CardQueue q;
    q.push_next("double_digits");
    auto a = q.tick(1.0, true);
    CHECK(a && a->id == "double_digits" && a->next);
    q.push("double_digits"); // earned while the NEXT UP card is still queued
    q.drop_next();
    auto b = q.tick(1.0, true);
    CHECK(b && b->id == "double_digits" && !b->next);
}

TEST(next_up_never_drains_to_the_popup)
{
    tc::CardQueue q;
    q.push("hat_trick");
    q.push_next("double_digits");
    q.push("double_digits");
    auto left = q.drain();
    CHECK(left.size() == 2 && left[0] == "hat_trick" && left[1] == "double_digits" && q.empty());
    q.push_next("loyalty");
    CHECK(q.drain().empty() && q.empty());
}

// 1.2: a Hall of Fame this race unlocked goes when the correction takes back a trophy it needed
TEST(correction_takes_back_a_hall_of_fame_it_completed)
{
    std::array<tc::Progress, tc::kTrophyCount> p{};
    for (size_t i = 0; i < tc::kTrophyCount; i++) {
        p[i].id = tc::kTrophies[i].id;
        p[i].unlocked = p[i].id != "hall_of_fame" && p[i].id != "marathon_man" && p[i].id != "world_champion";
    }
    const char *src = "race:2026-12-28:spa";
    std::vector<tc::Unlock> u{{"world_champion", "2026-12-20", "career", false}, {"hall_of_fame", "2026-12-28", src, false}};
    CHECK(tc::hall_of_fame_lost(p, u, src, false));                       // marathon_man was taken back
    CHECK(!tc::hall_of_fame_lost(p, u, "race:2026-12-28:monza", false)); // another race earned it: it stays
    u.push_back({"marathon_man", "2026-12-20", "history", false});
    CHECK(!tc::hall_of_fame_lost(p, u, src, false)); // still complete
}
