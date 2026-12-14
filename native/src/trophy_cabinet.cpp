// Trophy Cabinet: a Swofty Launcher addon for F1 25.
// Offline achievements. Every game value comes from the Swofty std library (live state, career, standings,
// storage, events); the addon resolves no bindings, registers no mixins and reads no memory itself. What it
// shows goes through the game's own UI: the race HUD notification, the game's popup, and a settings-page
// screen (ui/trophy_cabinet.ui) whose values it writes as view-model leaves.
#include <swofty/career.hpp>
#include <swofty/events.hpp>
#include <swofty/hud.hpp>
#include <swofty/hud_leaves.hpp>
#include <swofty/live.hpp>
#include <swofty/mixin.hpp>
#include <swofty/popup.hpp>
#include <swofty/standings.hpp>
#include <swofty/storage.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "career_logic.hpp"
#include "catalogue.hpp"
#include "present.hpp"
#include "race_tracker.hpp"
#include "records.hpp"
#include "trophies.hpp"

namespace live = swofty::live;
namespace hud = swofty::hud;
namespace st = swofty::storage;
namespace ev = swofty::events;

SWOFTY_SETTING(bool, notifications, true);
SWOFTY_SETTING(std::string_view, min_length, "quarter"); // "quarter" (25% or longer) or "any"
SWOFTY_SETTING(bool, detailed_log, false);

namespace {

#ifdef TC_TEST_BUILD
constexpr const char *kVersion = "v1.0.0-tc5";
constexpr bool kTestBuild = true;
#else
constexpr const char *kVersion = "v1.0.0";
constexpr bool kTestBuild = false;
#endif

constexpr const char *kRaces = "races.csv";
constexpr const char *kLaps = "laps_led.csv";
constexpr const char *kTrophiesFile = "trophies.csv";
constexpr const char *kCareerDir = "careers";
constexpr const char *kDevPreview = "dev_preview.txt";
constexpr const char *kDevAnyLength = "dev_any_length.txt";
constexpr double kSampleEvery = 0.1;  // seconds between race samples
constexpr double kCareerEvery = 1.0;  // seconds between career checks
constexpr double kBeginWait = 3.0;    // a session with no player after this long begins anyway (split screen)
constexpr double kStateEvery = 10.0;  // test builds: a state line

void tlog(const char *fmt, ...)
{
    char body[768];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(body, sizeof body, fmt, ap);
    va_end(ap);
    swofty::log("[trophy-cabinet %s] %s", kVersion, body);
}

std::string today()
{
    std::time_t t = std::time(nullptr);
    std::tm *lt = std::localtime(&t);
    char buf[16];
    if (!lt || !std::strftime(buf, sizeof buf, "%Y-%m-%d", lt))
        return "1970-01-01";
    return buf;
}

std::string epoch_ms()
{
    using namespace std::chrono;
    return std::to_string(duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
}

// A career key as a file name: letters, digits, '-' and '_' only.
bool safe_key(const std::string &k)
{
    if (k.empty() || k.size() > 40)
        return false;
    for (char c : k)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_'))
            return false;
    return true;
}

std::string read_file(const char *path)
{
    std::string text;
    if (st::read(path, text) != st::Result::ok)
        text.clear();
    return text;
}

// Files whose last line was cut off when loaded (a crash mid-append): their next append starts a new line.
std::vector<std::string> &cut_files()
{
    static std::vector<std::string> files;
    return files;
}

st::Result append_line(const std::string &path, const std::string &line)
{
    auto &cut = cut_files();
    auto it = std::find(cut.begin(), cut.end(), path);
    std::string text = (it != cut.end() ? "\n" : "") + line + "\n";
    st::Result r = st::append(path, text);
    if (r == st::Result::ok && it != cut.end())
        cut.erase(it);
    return r;
}

std::string read_checked(const char *path)
{
    std::string text = read_file(path);
    if (tc::needs_newline(text)) {
        cut_files().push_back(path);
        tlog("%s ends in a cut-off line (skipped); the next record starts on a new line", path);
    }
    return text;
}

bool exists(const char *path)
{
    uint64_t n = 0;
    return st::size(path, &n) == st::Result::ok;
}

struct Screen {
    hud::Leaves L{"view_model_data.hud_tc_"};
    hud::TextLeaf title = L.text("title");
    hud::TextLeaf about = L.text("about");
    std::array<hud::TextLeaf, tc::kTrophyCount> values = make_values();

    std::array<hud::TextLeaf, tc::kTrophyCount> make_values()
    {
        std::array<hud::TextLeaf, tc::kTrophyCount> v{};
        for (int i = 0; i < int(tc::kTrophyCount); i++) {
            char key[16];
            std::snprintf(key, sizeof key, "r%02d_value", i);
            v[i] = L.text(key, 64);
        }
        return v;
    }
};

// The context a session.start's events Context gives: Swofty multiplayer room, mode, content.
struct SessionFacts {
    bool have = false;
    bool in_room = false;
    bool excluded_mode = false;
    std::string mode;
    std::string content;
    int career_year = 0;
};

struct State {
    std::recursive_mutex mu;
    double clock = 0, next_sample = 0, next_career = 0, next_state = 0;
    bool storage_ok = false;

    // history
    std::vector<tc::RaceRecord> races;
    std::vector<tc::LapLed> laps;
    std::vector<tc::Unlock> unlocks;
    tc::CareerFacts facts;
    std::array<tc::Progress, tc::kTrophyCount> progress{};

    // this session
    bool session_open = false, begun = false;
    double session_started_at = 0;
    tc::RaceTracker tracker;
    SessionFacts facts_now;
    std::vector<std::string> flow_names; // flow states seen since the last session unload
    bool multiplayer_flow = false;
    std::vector<std::string_view> pending_popup;
    uint32_t last_generation = ~0u;
    bool dev = false;

    // career
    std::string career_key;
    uint64_t standings_seq = ~0ull;
    tc::CareerFile career;

    // screen
    Screen *screen = nullptr;
    bool screen_dirty = true;
    uint32_t leaf_generation = 0;
};

State &g()
{
    static State s;
    return s;
}

bool dev_switch(const char *file) { return g().storage_ok && exists(file); }

// ---- history -------------------------------------------------------------------------------------------------

void load_careers()
{
    State &s = g();
    s.facts.titles.clear();
    char buf[16384];
    size_t len = 0;
    if (st::list(kCareerDir, buf, sizeof buf, &len) != st::Result::ok)
        return;
    std::string_view names(buf, len);
    size_t start = 0;
    while (start < names.size()) {
        size_t end = names.find('\n', start);
        std::string_view n = names.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        start = end == std::string_view::npos ? names.size() : end + 1;
        if (n.empty() || n.back() == '/')
            continue;
        std::string path = std::string(kCareerDir) + "/" + std::string(n);
        tc::CareerFile f = tc::load_career(read_file(path.c_str()));
        for (const auto &[season, id] : f.titles)
            s.facts.titles.push_back(id);
    }
}

// Re-derives everything; new unlocks are appended to trophies.csv and returned. dev: also count dev rows.
std::vector<std::string_view> rederive(const char *source, bool dev)
{
    State &s = g();
    s.progress = tc::derive(s.races, s.laps, s.facts, dev);
    auto fresh = tc::newly_unlocked(s.progress, s.unlocks, dev);
    std::string date = today();
    for (std::string_view id : fresh) {
        tc::Unlock u{std::string(id), date, source, dev};
        s.unlocks.push_back(u);
        if (s.storage_ok) {
            auto r = append_line(kTrophiesFile, tc::to_line(u));
            if (r != st::Result::ok)
                tlog("saving the unlock %s failed (%s)", u.id.c_str(), st::name(r));
        }
        tlog("UNLOCKED %s%s (%s)", u.id.c_str(), dev ? " [dev]" : "", source);
    }
    if (!fresh.empty() || dev)
        s.progress = tc::derive(s.races, s.laps, s.facts, false); // the screen shows real progress only
    s.screen_dirty = true;
    return fresh;
}

void load_history()
{
    State &s = g();
    auto races = tc::load_races(read_checked(kRaces));
    auto laps = tc::load_laps(read_checked(kLaps));
    auto unlocks = tc::load_unlocks(read_checked(kTrophiesFile));
    s.races = std::move(races.rows);
    s.laps = std::move(laps.rows);
    s.unlocks = std::move(unlocks.rows);
    load_careers();
    tlog("history: %zu race(s), %zu lap(s) led, %zu unlock(s), %zu career title(s); bad lines skipped: %zu/%zu/%zu",
         s.races.size(), s.laps.size(), s.unlocks.size(), s.facts.titles.size(), races.skipped, laps.skipped,
         unlocks.skipped);
    auto silent = rederive("history", false);
    if (!silent.empty())
        tlog("%zu trophy(ies) restored from history without an announcement", silent.size());
    int n = 0;
    for (const tc::Progress &p : s.progress)
        n += p.unlocked;
    tlog("cabinet: %d / 25", n);
}

// ---- announcements -------------------------------------------------------------------------------------------

void announce_toast(const std::vector<std::string_view> &ids)
{
    for (std::string_view id : ids) {
        if (!notifications) {
            tlog("notification off: no toast for %.*s", int(id.size()), id.data());
            continue;
        }
        hud::Result r = hud::toast(tc::kToastTitle, tc::toast_detail(id), 5);
        tlog("toast %.*s: %s", int(id.size()), id.data(), hud::name(r));
    }
}

void show_popup(const char *why)
{
    State &s = g();
    if (s.pending_popup.empty())
        return;
    if (notifications) {
        auto [title, body] = tc::popup_text(s.pending_popup);
        swofty::popup::Result r = swofty::popup::show(title, body);
        tlog("popup (%s) with %zu trophy(ies): %s", why, s.pending_popup.size(), swofty::popup::name(r));
    } else {
        tlog("notifications off: no popup for %zu trophy(ies)", s.pending_popup.size());
    }
    s.pending_popup.clear();
}

// ---- the screen ------------------------------------------------------------------------------------------------

void publish_screen()
{
    State &s = g();
    if (!s.screen)
        return;
    uint32_t gen = hud::Leaves::generation();
    if (!s.screen_dirty && gen == s.leaf_generation)
        return;
    s.leaf_generation = gen;
    s.screen_dirty = false;
    bool preview = dev_switch(kDevPreview);
    Screen &sc = *s.screen;
    int unlocked = 0;
    std::string latest_id, latest_date;
    for (size_t i = 0; i < s.progress.size(); i++) {
        tc::Progress p = s.progress[i];
        std::string date;
        for (const tc::Unlock &u : s.unlocks)
            if (!u.dev && u.id == p.id)
                date = u.date;
        if (preview) {
            p.unlocked = true;
            date = "2026-12-13";
        }
        unlocked += p.unlocked;
        if (p.unlocked && date >= latest_date) {
            latest_date = date;
            latest_id = std::string(p.id);
        }
        sc.L.set(sc.values[i], tc::row_value(p, date));
    }
    sc.L.set(sc.title, tc::screen_title(unlocked));
    sc.L.set(sc.about, tc::about_text(unlocked, latest_id, latest_date));
    sc.L.flush();
    if (detailed_log || preview)
        tlog("screen: %d / 25 published%s", unlocked, preview ? " (dev preview: everything shown unlocked)" : "");
}

// ---- careers -----------------------------------------------------------------------------------------------

void career_tick()
{
    State &s = g();
    swofty::career::State cs{};
    if (swofty::career::state(&cs) != swofty::career::Result::ok || !cs.loaded ||
        (cs.mode != SWOFTY_CAREER_MY_TEAM && cs.mode != SWOFTY_CAREER_DRIVER) || cs.humans > 1)
        return;
    std::string key(cs.key, strnlen(cs.key, sizeof cs.key));
    if (!safe_key(key))
        return;
    std::string path = std::string(kCareerDir) + "/" + key + ".txt";
    if (key != s.career_key) {
        s.career_key = key;
        s.career = tc::load_career(read_checked(path.c_str()));
        s.standings_seq = ~0ull;
        tlog("career %s: %zu season start(s), %zu title(s) on file", key.c_str(), s.career.starts.size(),
             s.career.titles.size());
    }
    auto season = swofty::standings::season();
    if (!season || season->seq == s.standings_seq)
        return;
    s.standings_seq = season->seq;
    int si = season->season_index;
    auto cons = swofty::standings::constructors();

    if (season->scored == 0 && !cons.empty() && !s.career.start_for(si)) {
        tc::SeasonStart start{si, {}};
        for (const auto &row : cons)
            start.team_order.push_back(row.team);
        s.career.starts.push_back(start);
        auto r = append_line(path, tc::season_start_line(start));
        tlog("career %s season %d: season-start constructors' order saved (%zu teams, %s)", key.c_str(), si,
             start.team_order.size(), st::name(r));
    }

    if (!swofty::standings::complete(*season))
        return;
    // the next season starts in this season's final constructors' order: save it now, because a career's
    // standings may only show up after the next season's first round has scored (test 3)
    if (!cons.empty() && !s.career.start_for(si + 1)) {
        tc::SeasonStart next{si + 1, {}};
        for (const auto &row : cons)
            next.team_order.push_back(row.team);
        s.career.starts.push_back(next);
        auto r = append_line(path, tc::season_start_line(next));
        tlog("career %s season %d: next season's start order saved from the final table (%s)", key.c_str(), si + 1,
             st::name(r));
    }
    for (const auto &[season_done, id] : s.career.titles)
        if (season_done == si)
            return; // this season's titles were settled before
    tc::TitleCheck c;
    c.complete = true;
    c.season_index = si;
    c.rounds = season->rounds;
    c.my_team = cs.mode == SWOFTY_CAREER_MY_TEAM;
    for (const auto &row : swofty::standings::drivers())
        if (swofty::standings::is_player(row)) {
            c.player_p1_drivers = row.position == 1;
            c.player_team = row.team;
        }
    for (const auto &row : cons)
        if (swofty::standings::is_player(row))
            c.player_p1_constructors = row.position == 1;
    const tc::SeasonStart *start = s.career.start_for(si);
    std::optional<tc::SeasonStart> start_copy = start ? std::optional<tc::SeasonStart>(*start) : std::nullopt;
    int counted = tc::counted_rounds(s.races, key, si);
    std::string why;
    auto titles = tc::titles_earned(c, start_copy, counted, &why);
    tlog("career %s season %d complete: drivers P1 %s, constructors P1 %s, counted %d of %d rounds -> %zu title(s)%s%s",
         key.c_str(), si, c.player_p1_drivers ? "yes" : "no", c.player_p1_constructors ? "yes" : "no", counted, c.rounds,
         titles.size(), why.empty() ? "" : "; ", why.c_str());
    // remember the season as settled even with no title, so it isn't re-checked
    std::vector<std::string> lines = titles.empty() ? std::vector<std::string>{"none"} : titles;
    for (const std::string &id : lines) {
        s.career.titles.emplace_back(si, id);
        append_line(path, tc::title_line(si, id));
        if (id != "none")
            s.facts.titles.push_back(id);
    }
    auto fresh = rederive("career", false);
    if (!fresh.empty()) {
        s.pending_popup.insert(s.pending_popup.end(), fresh.begin(), fresh.end());
        if (!s.session_open)
            show_popup("career title");
    }
}

// ---- the race ------------------------------------------------------------------------------------------------

tc::Context make_context(const live::Session &ls)
{
    State &s = g();
    tc::Context c;
    swofty::career::State cs{};
    bool career = swofty::career::state(&cs) == swofty::career::Result::ok && cs.loaded &&
                  (cs.mode == SWOFTY_CAREER_MY_TEAM || cs.mode == SWOFTY_CAREER_DRIVER);
    if (career) {
        c.mode = cs.mode == SWOFTY_CAREER_MY_TEAM ? tc::Mode::my_team : tc::Mode::driver;
        c.career_key = std::string(cs.key, strnlen(cs.key, sizeof cs.key));
        c.humans = cs.humans;
        if (auto season = swofty::standings::season()) {
            c.season_index = season->season_index;
            c.season_year = season->year;
        }
        if (!c.season_year)
            c.season_year = s.facts_now.career_year;
    }
    c.season_key = tc::season_key(career, c.season_year, s.facts_now.content);
    c.in_room = s.facts_now.in_room;
    c.excluded_mode = s.facts_now.excluded_mode;
    c.multiplayer_route = s.multiplayer_flow;
    s.dev = dev_switch(kDevAnyLength) || dev_switch(kDevPreview);
    c.dev = s.dev;
    c.any_length = std::string_view(min_length) == "any" || dev_switch(kDevAnyLength);
    c.date = today();
    c.session_id = epoch_ms();

    // the teammate: the other racer with the player's team badge texture (as Teammate Tracker does: the
    // texture path is set in My Team too, where the badge key is empty)
    if (ls.player >= 0) {
        auto mine = live::team_badge_texture(uint32_t(ls.player));
        for (uint32_t v = 0; mine && v < live::max_cars; v++) {
            if (v == uint32_t(ls.player))
                continue;
            auto car = live::car(v);
            if (!car || !live::is_racer(*car))
                continue;
            auto theirs = live::team_badge_texture(v);
            if (theirs && *theirs == *mine) {
                c.teammate_vehicle = v;
                break;
            }
        }
    }
    tlog("race context: mode %c, career '%s' season %d year %d, season key '%s', humans %u, room %s, mode '%s'%s, "
         "multiplayer menus %s, any length %s, teammate %s%s",
         char(c.mode), c.career_key.c_str(), c.season_index, c.season_year, c.season_key.c_str(), c.humans,
         c.in_room ? "yes" : "no", s.facts_now.mode.c_str(), c.excluded_mode ? " (excluded)" : "",
         c.multiplayer_route ? "yes" : "no", c.any_length ? "yes" : "no",
         c.teammate_vehicle ? std::to_string(*c.teammate_vehicle).c_str() : "none", c.dev ? ", DEV" : "");
    return c;
}

tc::SessionSnap make_snap(const live::Session &ls, bool log_flags)
{
    tc::SessionSnap snap;
    snap.type = ls.type;
    snap.game_mode = ls.game_mode;
    snap.player = ls.player;
    snap.generation = ls.generation;
    snap.total_laps = live::total_laps(ls);
    snap.track_length_m = ls.track_length_m;
    snap.track = std::string(ls.track_name, strnlen(ls.track_name, sizeof ls.track_name));
    if (auto f = live::fastest_lap(ls))
        snap.fastest_lap_vehicle = f->vehicle;
    if (auto w = live::weather(); w && (w->have & SWOFTY_LIVE_WEATHER_HAVE_TRACK_WETNESS))
        snap.wetness = w->track_wetness;
    snap.hud_visible = live::hud_visible(ls).value_or(false);
    snap.replay = (live::hud_hidden_by(ls) & SWOFTY_LIVE_HUD_REPLAY) != 0;
    std::string flags;
    for (uint32_t v = 0; v < live::max_cars; v++) {
        auto car = live::car(v);
        if (!car)
            continue;
        tc::CarSnap c;
        c.vehicle = v;
        c.racer = live::is_racer(*car);
        c.player = live::is_player(*car);
        c.ai_driving = live::ai_driving(*car);
        // only what the live state read this frame: a clear have bit is unknown, never 0
        if (live::has(*car, SWOFTY_LIVE_HAVE_CLASS)) {
            c.position = car->position;
            c.result_status = car->result_status;
        }
        if (live::has(*car, SWOFTY_LIVE_HAVE_PROGRESS))
            c.lap = car->lap;
        if (live::has(*car, SWOFTY_LIVE_HAVE_PENALTIES)) {
            c.warnings = car->warnings;
            c.track_limit_warnings = car->track_limit_warnings;
            c.drive_through = car->drive_through;
            c.stop_go = car->stop_go;
            c.time_penalty_s = car->time_penalty_s;
        }
        if (live::has(*car, SWOFTY_LIVE_HAVE_TYRE))
            c.tyre = car->tyre_letter;
        if (ls.player >= 0 && v == uint32_t(ls.player)) {
            if (auto d = live::car_detail(v))
                if (auto grid = live::grid_position(*d))
                    c.grid = *grid;
        }
        if (log_flags && c.racer)
            flags += " " + std::to_string(v) + (c.player ? "P" : "") + (c.ai_driving ? "a" : "H");
        snap.cars.push_back(std::move(c));
    }
    if (log_flags)
        tlog("cars at the first sample (vehicle, P player, a AI-driven, H human):%s", flags.c_str());
    return snap;
}

void race_frame()
{
    State &s = g();
    auto ls = live::session();
    if (!ls)
        return;
    bool first = false;
    if (!s.begun) {
        if (ls->player < 0 && s.clock - s.session_started_at < kBeginWait)
            return;
        tc::Context c = make_context(*ls);
        s.tracker.begin(c);
        s.begun = true;
        first = true;
        s.last_generation = ls->generation;
        if (detailed_log) {
            auto w = live::weather();
            tlog("session: type %u, game mode %u, track '%.*s' %.0f m, total laps %s, wetness %s", ls->type, ls->game_mode,
                 int(strnlen(ls->track_name, sizeof ls->track_name)), ls->track_name, ls->track_length_m,
                 live::total_laps(*ls) ? std::to_string(*live::total_laps(*ls)).c_str() : "unknown",
                 w && (w->have & SWOFTY_LIVE_WEATHER_HAVE_TRACK_WETNESS) ? std::to_string(w->track_wetness).c_str()
                                                                         : "unknown");
        }
    }
    // the player's team (memory read): once at the start and when the car set changes
    tc::SessionSnap snap = make_snap(*ls, first && (detailed_log || kTestBuild));
    if (ls->player >= 0) {
        static std::string team;
        if (first || ls->generation != s.last_generation) {
            team.clear();
            if (auto b = live::team_badge(uint32_t(ls->player)))
                team = *b;
            else if (swofty::career::State cs{}; swofty::career::state(&cs) == swofty::career::Result::ok &&
                                                 cs.loaded && cs.mode == SWOFTY_CAREER_MY_TEAM)
                team = "my_team";
            s.last_generation = ls->generation;
        }
        for (tc::CarSnap &c : snap.cars)
            if (c.vehicle == uint32_t(ls->player))
                c.team_key = team;
    }
    if (auto led = s.tracker.frame(snap)) {
        s.laps.push_back(*led);
        if (s.storage_ok)
            append_line(kLaps, tc::to_line(*led));
        if (detailed_log)
            tlog("lap %d led", led->lap);
        auto fresh = rederive(("lap:" + led->session_id).c_str(), s.dev);
        if (!fresh.empty() && snap.hud_visible)
            announce_toast(fresh);
        else if (!fresh.empty())
            s.pending_popup.insert(s.pending_popup.end(), fresh.begin(), fresh.end());
    }
}

void settle(int64_t why)
{
    State &s = g();
    if (!s.begun)
        return;
    if (why == 1) {
        s.tracker.restart();
        tlog("restart: this attempt is thrown away");
        s.begun = false; // the restarted session begins afresh on its first frame
        return;
    }
    auto out = s.tracker.settle();
    s.begun = false;
    if (detailed_log)
        for (const std::string &line : s.tracker.detail())
            tlog("%s", line.c_str());
    if (auto n = std::get_if<tc::NotCounted>(&out)) {
        if (*n != tc::NotCounted::not_race || detailed_log)
            tlog("race not counted: %s", tc::name(*n));
        return;
    }
    const tc::RaceRecord &r = std::get<tc::RaceRecord>(out);
    s.races.push_back(r);
    if (s.storage_ok) {
        auto res = append_line(kRaces, tc::to_line(r));
        if (res != st::Result::ok)
            tlog("saving the race failed (%s): it counts for this session only", st::name(res));
    }
    tlog("race counted: %c, %s, team %s, season '%s', grid P%d -> P%d (status %d), led %d/%d, FL %s, wet %s, clean %s, "
         "teammate %c, %.1f km%s",
         char(r.mode), r.track.c_str(), r.team.c_str(), r.season_key.c_str(), r.grid, r.finish_pos, int(r.status),
         r.laps_led, r.laps, r.fastest_lap ? "yes" : "no", r.wet ? "yes" : "no", r.clean ? "yes" : "no", r.beat_teammate,
         r.length_km, r.dev ? " [dev]" : "");
    auto fresh = rederive(("race:" + r.date + ":" + r.track).c_str(), s.dev);
    if (detailed_log) {
        auto shown = tc::derive(s.races, s.laps, s.facts, s.dev);
        for (const tc::Progress &p : shown)
            tlog("  %.*s: %s", int(p.id.size()), p.id.data(), p.verdict.c_str());
    }
    s.pending_popup.insert(s.pending_popup.end(), fresh.begin(), fresh.end());
}

// ---- callbacks ---------------------------------------------------------------------------------------------

void frame(double dt, void *)
{
    State &s = g();
    std::lock_guard lock(s.mu);
    s.clock += dt;
    if (s.clock >= s.next_sample) {
        s.next_sample = s.clock + kSampleEvery;
        if (s.session_open && live::available())
            race_frame();
        else if (!s.pending_popup.empty() && !s.session_open)
            show_popup("back in the menus");
    }
    if (s.clock >= s.next_career) {
        s.next_career = s.clock + kCareerEvery;
        career_tick();
    }
    if (kTestBuild && s.clock >= s.next_state) {
        s.next_state = s.clock + kStateEvery;
        tlog("state: session %s, begun %s, pending popup %zu, races %zu, laps led %zu, unlocks %zu",
             s.session_open ? "open" : "closed", s.begun ? "yes" : "no", s.pending_popup.size(), s.races.size(),
             s.laps.size(), s.unlocks.size());
    }
    publish_screen();
}

void on_session_start(const SwoftyEvent *, void *)
{
    State &s = g();
    std::lock_guard lock(s.mu);
    s.session_open = true;
    s.begun = false;
    s.session_started_at = s.clock;
    if (detailed_log)
        tlog("session.start");
}

void on_session_end(const SwoftyEvent *e, void *)
{
    State &s = g();
    std::lock_guard lock(s.mu);
    settle(e ? e->a : 0);
    s.session_open = false;
}

void on_session_unload(const SwoftyEvent *, void *)
{
    State &s = g();
    std::lock_guard lock(s.mu);
    s.session_open = false;
    s.begun = false;
    s.facts_now = {};
    s.flow_names.clear();
    s.multiplayer_flow = false;
    if (!s.pending_popup.empty())
        show_popup("session unload");
}

void on_flow_state(const SwoftyEvent *e, void *)
{
    if (!e || !e->data || e->a != SWOFTY_FLOW_ENTERING)
        return;
    auto *f = static_cast<const SwoftyFlowState *>(e->data);
    std::string name(f->name, strnlen(f->name, sizeof f->name));
    State &s = g();
    std::lock_guard lock(s.mu);
    if (s.flow_names.size() < 256)
        s.flow_names.push_back(name);
    if (tc::multiplayer_state_name(name)) {
        if (!s.multiplayer_flow)
            tlog("flow state '%s' looks like a multiplayer or online menu: the next race won't count", name.c_str());
        s.multiplayer_flow = true;
    }
    if (detailed_log)
        tlog("flow state %s", name.c_str());
}

#if __has_include(<swofty/record.hpp>)
void on_session_context(std::span<const std::byte>, const ev::Context &ctx)
{
    State &s = g();
    std::lock_guard lock(s.mu);
    SessionFacts f;
    f.have = true;
    ev::Mode m = ctx.mode();
    f.excluded_mode = m == ev::Mode::split_screen || m == ev::Mode::online_career;
    f.mode = ev::detail::mode_name(m);
    f.in_room = ctx.room().has_value();
    f.content = ctx.content().id;
    if (const auto &c = ctx.career())
        f.career_year = c->year;
    s.facts_now = f;
    tlog("session context: mode %s, content '%s', career year %d, room %s", f.mode.c_str(), f.content.c_str(),
         f.career_year, f.in_room ? "yes" : "no");
}
#endif

} // namespace

SWOFTY_ON_LOAD
{
    State &s = g();
    std::lock_guard lock(s.mu);
    s.storage_ok = st::available();
    tlog("loaded! live %s, race HUD notifications %s, popup %s, storage %s, notifications %s, minimum race %.*s, "
         "detailed log %s",
         live::available() ? "on" : "waiting for a session", hud::available() ? "on" : "off",
         swofty::popup::available() ? "on" : "off", s.storage_ok ? "on" : "OFF: nothing will be saved",
         notifications ? "on" : "off", int(std::string_view(min_length).size()), std::string_view(min_length).data(),
         detailed_log ? "on" : "off");
    if (s.storage_ok)
        load_history();
    if (dev_switch(kDevPreview))
        tlog("DEV: %s is present: the screen shows every trophy unlocked and races are marked dev", kDevPreview);
    if (dev_switch(kDevAnyLength))
        tlog("DEV: %s is present: races of any length count, marked dev", kDevAnyLength);
    static Screen screen;
    s.screen = &screen;
    auto check = [](const char *what, ev::Result r) {
        if (r != ev::Result::ok)
            tlog("%s not registered (%d)", what, int(r));
    };
    check("frame callback", ev::on_frame(frame));
    check("session.start", ev::subscribe(SWOFTY_EVENT_SESSION_START, on_session_start));
    check("session.end", ev::subscribe(SWOFTY_EVENT_SESSION_END, on_session_end));
    check("session.unload", ev::subscribe(SWOFTY_EVENT_SESSION_UNLOAD, on_session_unload));
    check("flow.state", ev::subscribe(SWOFTY_EVENT_FLOW_STATE, on_flow_state));
#if __has_include(<swofty/record.hpp>)
    check("session.start context", ev::on("session.start").after(on_session_context));
#else
    tlog("session context: this build has no typed events, so rooms and the season box aren't read");
#endif
}

SWOFTY_ADDON()
