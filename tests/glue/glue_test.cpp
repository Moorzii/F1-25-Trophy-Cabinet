// Drives the real addon source (native/src/trophy_cabinet.cpp) through whole races against the stand-in SDK in
// tests/glue/sdk. Each scenario runs in its own process, as each game launch does. Run: sh tests/glue.sh
#include "trophy_cabinet.cpp"

#include <sys/wait.h>
#include <unistd.h>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { fails++; std::printf("  FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct Seen {
    std::vector<SwoftyPaint> frames;
    bool any(std::string_view a, std::string_view b = {}) const
    {
        for (auto &f : frames)
            if (f.has(a) && (b.empty() || f.has(b)))
                return true;
        return false;
    }
};
static fake::World &W = fake::w();

static void run(double seconds, Seen *seen = nullptr)
{
    for (double t = 0; t < seconds; t += 0.05) {
        frame(0.05, nullptr);
        SwoftyPaint p;
        paint(&p, nullptr);
        if (seen && !p.texts.empty())
            seen->frames.push_back(p);
    }
}
static void start(std::string track, int grid, int laps = 20, std::string badge = "ferrari_26")
{
    W.session = true;
    W.track = track;
    W.laps = laps;
    W.hidden_by = 0;
    W.fastest = -1;
    W.cars.assign(20, {});
    for (int i = 0; i < 20; i++) {
        W.cars[i].position = i == 0 ? grid : (i <= grid - 1 ? i : i + 1);
        W.cars[i].grid = W.cars[i].position;
        W.cars[i].badge = i < 2 ? badge : "team" + std::to_string(i / 2);
    }
    W.cars[0].player = true;
    W.cars[0].ai = false;
    W.cars[0].warnings = 0; // a warning arrives on lap 1 (see drive), so no clean-race trophies
    SwoftyEvent e;
    on_session_start(&e, nullptr);
}
static void place(int pos)
{
    int was = W.cars[0].position;
    for (auto &c : W.cars)
        if (c.position == pos)
            c.position = was;
    W.cars[0].position = pos;
}
static void drive(int finish)
{
    run(0.5);
    place(finish);
    W.cars[0].warnings = 1;
    for (int l = 0; l < W.laps; l++) {
        for (auto &c : W.cars)
            c.lap = l;
        run(0.2);
    }
    for (auto &c : W.cars) {
        c.lap = W.laps;
        c.result_status = 3;
    }
}
static void end(int why = 0)
{
    SwoftyEvent e;
    e.a = why;
    on_session_end(&e, nullptr);
}
static void unload()
{
    SwoftyEvent e;
    on_session_unload(&e, nullptr);
    W.session = false;
    run(0.3);
}
static std::string old_races(int wins, std::string track = "monza")
{
    std::string s;
    for (int i = 0; i < wins; i++) // 1.1's own format, not dev; a P9 between wins keeps the streaks short
        s += "3,n,2026-12-20,g,,-1,2026,y2026," + track + ",mclaren_26,5,1,3,20,0,n,n,n,n,1,86.0,0,1,3\n"
             "3,n,2026-12-20,g,,-1,2026,y2026," + track + ",mclaren_26,5,9,3,20,0,n,n,n,n,1,86.0,0,9,3\n";
    return s;
}
static bool stored(std::string_view id) { return W.files["trophies.csv"].find(std::string(id) + ",") != std::string::npos; }

static void first_win_shows_unlocks()
{
    addon_load();
    start("brazil", 5);
    drive(1);
    Seen s;
    run(40, &s);
    CHECK(s.any("TROPHY UNLOCKED", "MAIDEN WIN"));
    CHECK(!s.any("NEXT UP"));
    CHECK(stored("maiden_win"));
    end();
    unload();
    CHECK(W.popups.empty());
}
static void no_unlock_shows_next_up()
{
    W.files["races.csv"] = old_races(8);
    addon_load();
    start("monza", 5, 20, "mclaren_26");
    drive(9);
    Seen s;
    run(12, &s);
    CHECK(s.any("NEXT UP", "DOUBLE DIGITS"));
    CHECK(s.any("2 TO GO", "8 / 10"));
    CHECK(!s.any("TROPHY UNLOCKED"));
    bool icon = false;
    for (auto &f : s.frames)
        for (auto &i : f.images)
            icon |= i == "tc_double_digits_dim";
    CHECK(icon);
    CHECK(s.frames.size() > 80 && s.frames.size() < 95); // 4.5 s at 20 fps, once
    end();
    unload();
    CHECK(W.popups.empty());
}
static void next_up_cut_short_never_pops_up()
{
    W.files["races.csv"] = old_races(8);
    addon_load();
    start("monza", 5, 20, "mclaren_26");
    drive(9);
    Seen s;
    run(3, &s);
    CHECK(s.any("NEXT UP", "DOUBLE DIGITS"));
    end();
    unload();
    CHECK(W.popups.empty());
}
static void setting_off_shows_nothing()
{
    next_up_card = false;
    W.files["races.csv"] = old_races(8);
    addon_load();
    start("monza", 5, 20, "mclaren_26");
    drive(9);
    Seen s;
    run(12, &s);
    CHECK(s.frames.empty() && W.files["races.csv"].size() > old_races(8).size());
}
static void unlock_after_a_next_up_for_the_same_trophy()
{
    W.files["races.csv"] = old_races(9);
    addon_load();
    start("monza", 5, 20, "mclaren_26");
    drive(9);
    Seen a;
    run(3, &a);
    CHECK(a.any("NEXT UP", "DOUBLE DIGITS"));
    end(1); // restart with the card still up
    start("monza", 5, 20, "mclaren_26");
    drive(1);
    Seen b;
    run(30, &b);
    CHECK(b.any("TROPHY UNLOCKED", "DOUBLE DIGITS"));
    CHECK(!b.any("NEXT UP"));
    CHECK(stored("double_digits"));
}
static void late_penalty_takes_the_win_back()
{
    addon_load();
    start("brazil", 5);
    drive(1);
    run(3);
    CHECK(stored("maiden_win"));
    place(4);
    run(0.3);
    end();
    unload();
    CHECK(!stored("maiden_win"));
    for (auto &p : W.popups)
        CHECK(p.find("MAIDEN") == std::string::npos && p.find("Maiden") == std::string::npos);
}
static void cabinet_every_section_draws()
{
    std::string races;
    for (const char *t : {"brazil", "monza", "texas", "spa_francorchamps", "imola", "monaco", "suzuka", "baku", "miami",
                          "losail", "jeddah", "mexico", "austria", "bahrain", "catalunya", "hungaroring"})
        races += old_races(1, t);
    W.files["races.csv"] = races;
    addon_load();
    run(0.5);
    CHECK(g_cab_icons);
    g_cab_open = true;
    for (int i = 0; i < 10; i++) {
        W.mx = 200;
        W.my = tc::cabl::kSecY + float(i) * tc::cabl::kSecStep + 20;
        W.click = true;
        run(0.05);
        W.click = false;
        run(0.05);
        SwoftyPaint p;
        paint(&p, nullptr);
        const char *want[] = {"0 OF", "", "", "", "", "", "", "SELECTED SEASON", "SELECTED TRACK", "SELECTED STAT"};
        if (i >= 7)
            CHECK(p.has(want[i]));
        if (i == 8) {
            CHECK(p.has("16 RACED, 16 WON AT") && p.has("16 TRACKS") && p.has("HUNGARORING") && p.has("SPA FRANCORCHAMPS") == false);
            for (int k = 0; k < 6; k++) { // hold down: to the last row
                W.keys = {VK_DOWN};
                run(0.05);
                W.keys = {};
                run(0.05);
            }
            SwoftyPaint q;
            paint(&q, nullptr);
            CHECK(q.has("SPA FRANCORCHAMPS") && q.has("BRAZIL"));
        }
    }
    W.session = true; // a race starts: the cabinet stops drawing
    SwoftyEvent e;
    on_session_start(&e, nullptr);
    SwoftyPaint p;
    paint(&p, nullptr);
    CHECK(p.texts.empty());
}
static void empty_install_cabinet()
{
    addon_load();
    run(0.5);
    g_cab_open = true;
    W.mx = 200, W.my = tc::cabl::kSecY + 8 * tc::cabl::kSecStep + 20, W.click = true;
    run(0.05);
    W.click = false;
    W.keys = {VK_DOWN};
    run(0.1);
    SwoftyPaint p;
    paint(&p, nullptr);
    CHECK(p.has("NO RACES YET") && p.has("0 / 40"));
}
static void upgrade_from_1_1_keeps_everything()
{
    std::string r = old_races(11), u = "maiden_win,2026-12-20,race:2026-12-20:monza,n\nhall_of_fame,2026-12-16,race:2026-12-16:spa,n\n";
    W.files["races.csv"] = r;
    W.files["trophies.csv"] = u;
    addon_load();
    run(5);
    CHECK(W.files["races.csv"] == r);
    CHECK(W.files["trophies.csv"].starts_with(u));
    CHECK(stored("double_digits"));
    CHECK(W.popups.empty() && W.toasts.empty());
}
// Brad's own files (all test races): nothing of theirs may count in a release build.
static void real_test_history()
{
    std::FILE *f = std::fopen("tests/glue/history_races.csv", "rb");
    CHECK(f != nullptr);
    if (!f)
        return;
    char b[8192];
    size_t n = std::fread(b, 1, sizeof b, f);
    std::fclose(f);
    W.files["races.csv"] = std::string(b, n);
    addon_load();
    run(0.5);
    g_cab_open = true;
    SwoftyPaint p;
    paint(&p, nullptr);
    CHECK(p.has("0 / 40") && p.has("0 TRACKS") && p.has("0 RACES"));
    CHECK(W.files.count("trophies.csv") == 0);
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    struct { const char *name; void (*fn)(); } all[] = {
#define S(x) {#x, x}
        S(first_win_shows_unlocks), S(no_unlock_shows_next_up), S(next_up_cut_short_never_pops_up),
        S(setting_off_shows_nothing), S(unlock_after_a_next_up_for_the_same_trophy), S(late_penalty_takes_the_win_back),
        S(cabinet_every_section_draws), S(empty_install_cabinet), S(upgrade_from_1_1_keeps_everything), S(real_test_history)};
    int bad = 0, n = 0;
    for (auto &t : all) {
        n++;
        pid_t p = fork();
        if (!p) {
            t.fn();
            if (fails)
                for (auto &l : W.log)
                    std::printf("    %s\n", l.c_str());
            _exit(fails ? 1 : 0);
        }
        int st = 0;
        waitpid(p, &st, 0);
        bool ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
        std::printf("%s %s%s\n", ok ? "ok  " : "FAIL", t.name, WIFSIGNALED(st) ? " (crashed)" : "");
        bad += !ok;
    }
    std::printf("%d scenarios, %d failed\n", n, bad);
    return bad != 0;
}
