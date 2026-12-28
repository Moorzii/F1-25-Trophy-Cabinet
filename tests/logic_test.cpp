// Host tests for Trophy Cabinet's logic headers: clang++ on Linux, no Swofty or Windows headers.
#include <cstdio>
#include <functional>
#include <vector>

static int g_failures = 0;
static int g_checks = 0;
#define CHECK(expr)                                                                \
    do {                                                                           \
        ++g_checks;                                                                \
        if (!(expr)) {                                                             \
            ++g_failures;                                                          \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);           \
        }                                                                          \
    } while (0)

struct TestCase { const char *name; std::function<void()> fn; };
static std::vector<TestCase> &tests() { static std::vector<TestCase> t; return t; }
struct Reg { Reg(const char *n, std::function<void()> f) { tests().push_back({n, std::move(f)}); } };
#define TEST(name) static void name(); static Reg reg_##name(#name, name); static void name()

// One .inc per logic header, added task by task.
#if __has_include("records_tests.inc")
#include "records_tests.inc"
#endif
#if __has_include("tracker_tests.inc")
#include "tracker_tests.inc"
#endif
#if __has_include("trophies_tests.inc")
#include "trophies_tests.inc"
#endif
#if __has_include("career_tests.inc")
#include "career_tests.inc"
#endif
#if __has_include("final_gate_tests.inc")
#include "final_gate_tests.inc"
#endif
#if __has_include("card_queue_tests.inc")
#include "card_queue_tests.inc"
#endif
#if __has_include("font_file_tests.inc")
#include "font_file_tests.inc"
#endif
#if __has_include("cabinet_tests.inc")
#include "cabinet_tests.inc"
#endif
#if __has_include("stats_tests.inc")
#include "stats_tests.inc"
#endif
#if __has_include("tracks_tests.inc")
#include "tracks_tests.inc"
#endif
#if __has_include("present_tests.inc")
#include "present_tests.inc"
#endif

int main()
{
    for (const TestCase &t : tests()) {
        int before = g_failures;
        t.fn();
        if (g_failures != before)
            std::printf("  in %s\n", t.name);
    }
    std::printf("%zu tests, %d checks, %d failures\n", tests().size(), g_checks, g_failures);
    return g_failures ? 1 : 0;
}
