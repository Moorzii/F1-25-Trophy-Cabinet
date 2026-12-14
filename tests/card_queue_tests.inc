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
