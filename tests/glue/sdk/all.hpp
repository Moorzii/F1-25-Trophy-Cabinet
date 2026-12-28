// Host stand-ins for the Swofty SDK calls trophy_cabinet.cpp makes, so the real addon source can be driven
// through whole races without the game (tests/glue/glue_test.cpp). Behaviour is the SDK's documented contract,
// not a copy of it: live state, storage in memory, events called by the test, and an overlay that records text.
#pragma once
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#define SWOFTY_SETTING(type, name, def) type name = def
#define SWOFTY_ON_LOAD void addon_load()
#define SWOFTY_ADDON()
enum { VK_SHIFT = 16, VK_TAB = 9, VK_PRIOR = 33, VK_NEXT, VK_END, VK_HOME, VK_LEFT, VK_UP, VK_RIGHT, VK_DOWN };
enum { SWOFTY_PAD_UP, SWOFTY_PAD_DOWN, SWOFTY_PAD_LEFT, SWOFTY_PAD_RIGHT, SWOFTY_PAD_LB, SWOFTY_PAD_RB };
enum { SWOFTY_CAREER_MY_TEAM = 1, SWOFTY_CAREER_DRIVER };
enum { SWOFTY_EVENT_FLOW_STATE, SWOFTY_EVENT_SESSION_END, SWOFTY_EVENT_SESSION_START, SWOFTY_EVENT_SESSION_UNLOAD };
enum { SWOFTY_FLOW_ENTERING = 1 };
enum : uint32_t { SWOFTY_LIVE_HAVE_CLASS = 1, SWOFTY_LIVE_HAVE_PENALTIES = 2, SWOFTY_LIVE_HAVE_PROGRESS = 4,
                  SWOFTY_LIVE_HAVE_TYRE = 8, SWOFTY_LIVE_WEATHER_HAVE_TRACK_WETNESS = 1, SWOFTY_LIVE_HUD_REPLAY = 4 };
struct SwoftyEvent { int64_t a = 0; const void *data = nullptr; };
struct SwoftyFlowState { char name[64]; };

struct SwoftyPaint {
    float w = 1920, h = 1080;
    std::vector<std::string> texts;
    std::vector<std::string> images;
    bool has(std::string_view s) const
    {
        for (auto &t : texts)
            if (t == s)
                return true;
        return false;
    }
};

namespace fake {
struct Car {
    bool racer = true, player = false, ai = true;
    int position = 0, result_status = 2, lap = 1, warnings = 0, track_limit_warnings = 0, drive_through = 0, stop_go = 0;
    float time_penalty_s = 0;
    char tyre_letter = 'S';
    int grid = 0;
    std::string badge;
};
struct World {
    bool session = false, hud = true;
    uint8_t hidden_by = 0;
    int laps = 10;
    std::string track = "brazil";
    float length_m = 4300, wetness = 0;
    int fastest = -1;
    std::vector<Car> cars;
    std::map<std::string, std::string> files;
    std::vector<std::string> popups, toasts, log;
    std::set<std::string> images;
    std::set<int> keys;
    float mx = -1, my = -1;
    bool click = false;
};
inline World &w() { static World x; return x; }
} // namespace fake

namespace swofty {
__attribute__((format(printf, 1, 2))) inline void log(const char *f, ...)
{
    char b[1024];
    va_list ap;
    va_start(ap, f);
    std::vsnprintf(b, sizeof b, f, ap);
    va_end(ap);
    fake::w().log.push_back(b);
}
namespace live {
inline constexpr uint32_t max_cars = 22;
struct Session { uint32_t type = 15, game_mode = 1; int player = 0; uint32_t generation = 1; float track_length_m = 0; char track_name[32] = {}; };
struct Fl { uint32_t vehicle; };
struct Weather { uint32_t have; float track_wetness; };
using Car = fake::Car;
inline bool available() { return true; }
inline std::optional<Session> session()
{
    if (!fake::w().session) return std::nullopt;
    Session s;
    s.track_length_m = fake::w().length_m;
    std::strncpy(s.track_name, fake::w().track.c_str(), 31);
    return s;
}
inline std::optional<int> total_laps(const Session &) { return fake::w().laps; }
inline std::optional<Fl> fastest_lap(const Session &) { return fake::w().fastest < 0 ? std::nullopt : std::optional<Fl>(Fl{uint32_t(fake::w().fastest)}); }
inline std::optional<Weather> weather() { return Weather{1, fake::w().wetness}; }
inline std::optional<bool> hud_visible(const Session &) { return fake::w().hud; }
inline uint32_t hud_hidden_by(const Session &) { return fake::w().hidden_by; }
inline const Car *car(uint32_t v) { return v < fake::w().cars.size() ? &fake::w().cars[v] : nullptr; }
inline const Car *car_detail(uint32_t v) { return car(v); }
inline std::optional<int> grid_position(const Car &c) { return c.grid; }
inline bool is_racer(const Car &c) { return c.racer; }
inline bool is_player(const Car &c) { return c.player; }
inline bool ai_driving(const Car &c) { return c.ai; }
inline bool has(const Car &, uint32_t) { return true; }
inline std::optional<std::string> team_badge(uint32_t v) { return car(v)->badge; }
inline std::optional<std::string> team_badge_texture(uint32_t v) { return car(v) ? std::optional(car(v)->badge) : std::nullopt; }
} // namespace live
#define FAKE_RESULT enum class Result { ok, unavailable, no_slot, missing }; inline const char *name(Result r) { return r == Result::ok ? "ok" : "not ok"; }
namespace hud { FAKE_RESULT inline bool available() { return true; }
inline Result toast(std::string_view t, std::string_view d, int) { fake::w().toasts.push_back(std::string(t) + "|" + std::string(d)); return Result::ok; } }
namespace popup { FAKE_RESULT inline bool available() { return true; }
inline Result show(std::string_view t, std::string_view b) { fake::w().popups.push_back(std::string(t) + "|" + std::string(b)); return Result::ok; } }
namespace game_assets { FAKE_RESULT inline bool available() { return false; } inline Result read(const char *, std::string &) { return Result::missing; } }
namespace storage {
FAKE_RESULT
inline bool available() { return true; }
inline Result read(std::string_view p, std::string &o) { auto &f = fake::w().files; auto i = f.find(std::string(p)); if (i == f.end()) return Result::missing; o = i->second; return Result::ok; }
inline Result write(std::string_view p, std::string_view t) { fake::w().files[std::string(p)] = std::string(t); return Result::ok; }
inline Result append(std::string_view p, std::string_view t) { fake::w().files[std::string(p)] += std::string(t); return Result::ok; }
template <class N> Result size(std::string_view p, N *n) { auto i = fake::w().files.find(std::string(p)); if (i == fake::w().files.end()) return Result::missing; *n = i->second.size(); return Result::ok; }
inline Result list(const char *, char *, size_t, size_t *) { return Result::missing; }
} // namespace storage
namespace events {
enum class Result { ok };
using Fn = void (*)(const SwoftyEvent *, void *);
inline Result on_frame(void (*)(double, void *)) { return Result::ok; }
inline Result subscribe(int, Fn) { return Result::ok; }
}
namespace career { enum class Result { ok, unavailable }; struct State { bool loaded = false; int mode = 0; uint32_t humans = 1; char key[48] = {}; }; inline Result state(State *) { return Result::unavailable; } }
namespace standings {
struct Season { int season_index = 0, year = 0, scored = 0, rounds = 0; uint64_t seq = 0; };
struct Row { uint32_t team = 0; int position = 0; };
inline std::optional<Season> season() { return std::nullopt; }
inline std::vector<Row> constructors() { return {}; }
inline std::vector<Row> drivers() { return {}; }
inline bool is_player(const Row &) { return false; }
inline bool complete(const Season &) { return false; }
}
namespace hud_slot {
enum class Result { ok, unavailable, no_slot };
inline const char *name(Result) { return "ok"; }
enum class Anchor { bottom_right };
struct Slot { const char *id, *name; float x, y, w, h; Anchor a; };
struct Placement { float x = 1430, y = 778, w = 453, h = 112, opacity = 1; bool shown = true, editor_open = false, visible = true; };
inline bool available() { return true; }
inline Result declare(const Slot &) { return Result::ok; }
template <class... A> Result get(A &&...) { return Result::ok; }
}
namespace overlay {
using Paint = SwoftyPaint;
FAKE_RESULT
namespace align { inline constexpr uint32_t left = 0, center = 1, right = 2, top = 32, middle = 4, bottom = 8, baseline = 16; }
namespace mouse { inline constexpr int left = 0; }
struct TextStyle { float size = 16; uint32_t rgba = 0xffffffff, align = 0; std::string_view font; float tracking = 0; };
struct Input { float x, y, wheel = 0; bool click;
    bool key_down(int k) const { return fake::w().keys.count(k) != 0; }
    bool pad_hit(int) const { return false; }
    bool clicked(int) const { return click; } };
inline bool available() { return true; }
inline bool v5() { return true; }
inline Input input(Paint *) { return {fake::w().mx, fake::w().my, 0, fake::w().click}; }
template <class F> Result on_paint(F) { return Result::ok; }
template <class... A> Result load_font_memory(A &&...) { return Result::ok; }
inline Result load_image(std::string_view id, std::string_view file)
{
    std::FILE *f = std::fopen(std::string(file).c_str(), "rb");
    if (!f) return Result::missing;
    std::fclose(f);
    fake::w().images.insert(std::string(id));
    return Result::ok;
}
inline void size(const Paint *p, float *w, float *h) { *w = p->w; *h = p->h; }
inline void measure(const Paint *, const TextStyle &t, std::string_view s, float *w, float *h) { *w = float(s.size()) * t.size * 0.6f; *h = t.size; }
inline void text(Paint *p, float, float, const TextStyle &, std::string_view s) { p->texts.push_back(std::string(s)); }
inline Result image(Paint *p, std::string_view id, float, float, float, float, uint32_t = 0) { p->images.push_back(std::string(id)); return Result::ok; }
inline void rect(Paint *, float, float, float, float, uint32_t) {}
inline void rect_outline(Paint *, float, float, float, float, float, uint32_t) {}
inline void circle_outline(Paint *, float, float, float, float, uint32_t) {}
inline void push_opacity(Paint *, float) {}
inline void pop_opacity(Paint *) {}
}
} // namespace swofty
