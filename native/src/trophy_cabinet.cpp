// Trophy Cabinet: a Swofty Launcher addon for F1 25.
// Offline achievements. Every game value comes from the Swofty std library (live state, career, standings,
// storage, events); the addon resolves no bindings, registers no mixins and reads no memory itself. What it
// shows goes through Swofty's OSD and UI systems: the unlock card (a hud.slot drawn with swofty/overlay.hpp), the
// race HUD notification, the game's popup, and the cabinet screen (ui/trophy_cabinet.ui) whose values it writes as
// view-model leaves.
#include <swofty/career.hpp>
#include <swofty/events.hpp>
#include <swofty/game_assets.hpp>
#include <swofty/hud.hpp>
#include <swofty/hud_slot.hpp>
#include <swofty/hud_leaves.hpp>
#include <swofty/live.hpp>
#include <swofty/mixin.hpp>
#include <swofty/overlay.hpp>
#include <swofty/popup.hpp>
#include <swofty/standings.hpp>
#include <swofty/storage.hpp>
#if __has_include(<swofty/record.hpp>)
#include <swofty/systems/content.hpp>
#include <swofty/systems/ui.hpp>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <atomic>
#include <mutex>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "cabinet_draw.hpp"
#include "cabinet_model.hpp"
#include "card_draw.hpp"
#include "card_queue.hpp"
#include "career_logic.hpp"
#include "catalogue.hpp"
#include "final_gate.hpp"
#include "font_file.hpp"
#include "present.hpp"
#include "race_tracker.hpp"
#include "records.hpp"
#include "trophies.hpp"

namespace live = swofty::live;
namespace hud = swofty::hud;
namespace st = swofty::storage;
namespace ev = swofty::events;
namespace ov = swofty::overlay;
namespace hs = swofty::hud_slot;
namespace ga = swofty::game_assets;

SWOFTY_SETTING(bool, notifications, true);
SWOFTY_SETTING(std::string_view, min_length, "quarter"); // "quarter" (25% or longer) or "any"
SWOFTY_SETTING(bool, detailed_log, false);
SWOFTY_SETTING(bool, next_up_card, true); // after a race that earns nothing: the trophy you are closest to

namespace {

#ifdef TC_TEST_BUILD
constexpr const char *kVersion = "v1.2.0-tc1";
constexpr bool kTestBuild = true;
#else
constexpr const char *kVersion = "v1.2.0";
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
constexpr int kStockYear = 2025;      // the base game's own season (its stock Grand Prix box)
constexpr hs::Slot kCardSlot{"card", "Trophy card", tc::kSlotX, tc::kSlotY, tc::kSlotW, tc::kSlotH,
                             hs::Anchor::bottom_right};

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


// The context a session.start's events Context gives: Swofty multiplayer room, mode, content.
struct SessionFacts {
    bool have = false;
    bool in_room = false;
    bool excluded_mode = false;
    std::string mode;
    std::string content;
    std::string setup_mode;
    std::optional<int> package_season; // the content package's season, when an addon box is loaded
    int career_year = 0;
};

// What the paint thread draws: a copy of the card on screen now, made on the frame thread.
struct CardPaint {
    bool have = false;
    bool next = false; // the NEXT UP card
    std::string id, name, line, icon, right;
    float progress = -1;
    bool icon_ok = false;
    tc::Tier tier = tc::Tier::bronze;
    float slide = 0;
    std::chrono::steady_clock::time_point stamp{};
};

std::mutex g_paint_mu;
CardPaint g_paint;

// The cabinet the paint thread draws: rebuilt on the frame thread when the trophies change, swapped in whole.
std::mutex g_cab_mu;
std::shared_ptr<const tc::Cabinet> g_cab;
std::atomic<bool> g_cab_open{false};        // the host screen is open (ui.route.open / ui.screen.built)
std::atomic<bool> g_cab_in_session{false};  // never drawn in a session
std::atomic<bool> g_cab_icons{false};       // the icon images are loaded
std::chrono::steady_clock::time_point g_cab_stamp{}; // the frame thread's last tick (under g_cab_mu)
std::atomic<bool> g_bold_ok{false}, g_reg_ok{false};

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
    std::vector<int> installed_years;

    // this session
    bool session_open = false, begun = false;
    double session_started_at = 0;
    tc::RaceTracker tracker;
    SessionFacts facts_now;
    std::vector<std::string> flow_names; // flow states seen since the last session unload
    bool multiplayer_flow = false;
    std::vector<std::string_view> pending_popup;
    // the queued NEXT UP card's progress and "N TO GO"
    int next_up_count = 0, next_up_target = 0;
    std::string next_up_to_go;
    tc::FinalGate gate;
    tc::CardQueue cards;
    bool settled_final = false;  // this race was settled at its final result
    size_t final_race = 0;       // its index in races
    std::array<tc::Progress, tc::kTrophyCount> at_final{};
    std::vector<std::string> icons_loaded;
    bool fonts_tried = false;
    bool slot_named = false;
    uint32_t last_generation = ~0u;
    bool dev = false;

    // career
    std::string career_key;
    uint64_t standings_seq = ~0ull;
    tc::CareerFile career;

    // screen
    bool screen_dirty = true; // the cabinet needs rebuilding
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
    s.facts.driver_titles.clear();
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
        std::string_view key = n.size() > 4 && n.substr(n.size() - 4) == ".txt" ? n.substr(0, n.size() - 4) : n;
        for (auto &t : tc::driver_titles(key, f, s.races))
            s.facts.driver_titles.push_back(std::move(t));
    }
}

// Re-derives everything; new unlocks are appended to trophies.csv and returned. dev: also count dev rows.
std::vector<std::string_view> rederive(const char *source, bool dev)
{
    State &s = g();
    s.progress = tc::derive(s.races, s.laps, s.facts, dev);
    auto fresh = tc::newly_unlocked(s.progress, s.unlocks, dev);
    if (std::find(fresh.begin(), fresh.end(), std::string_view("hall_of_fame")) == fresh.end()) {
        // kept unlocks count too: the history alone may no longer show every trophy you earned
        std::vector<tc::Unlock> kept = s.unlocks;
        for (std::string_view id : fresh)
            kept.push_back({std::string(id), "", source, dev});
        if (tc::hall_of_fame_due(s.progress, kept, dev))
            fresh.push_back(tc::find_trophy("hall_of_fame")->id);
    }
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
    tlog("cabinet: %d / %zu", n, tc::kTrophyCount);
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

// ---- the card ------------------------------------------------------------------------------------------------

bool cards_available() { return ov::available() && hs::available(); }

bool try_font(const char *uri, const char *id)
{
    std::string bytes;
    ga::Result r = ga::read(uri, bytes);
    if (r != ga::Result::ok) {
        tlog("font %s: %s", uri, ga::name(r));
        return false;
    }
    // The .font resource may wrap the font file: only a validated font header is handed to the loader.
    auto font = tc::find_sfnt(bytes);
    if (!font) {
        tlog("font %s: %zu bytes, no valid font inside", uri, bytes.size());
        return false;
    }
    ov::Result lr = ov::load_font_memory(id, bytes.data() + font->first, font->second);
    tlog("font %s: %s", uri, lr == ov::Result::ok ? "loaded" : ov::name(lr));
    return lr == ov::Result::ok;
}

// The game's own fonts for the card, once the game's files can be read (outside paint).
void load_card_fonts()
{
    State &s = g();
    if (s.fonts_tried || !ga::available() || !ov::available())
        return;
    s.fonts_tried = true;
    if (!ov::v5()) {
        tlog("font: this launcher's overlay has no font loading; the card uses the built-in font");
        return;
    }
    g_bold_ok = try_font("eaid://ui_package/art/fonts/formula1-tv-600_bold_web.font", "tc_bold");
    g_reg_ok = try_font("eaid://ui_package/art/fonts/formula1_cyrgrk-display-reg-web.font", "tc_reg");
}

// A trophy's lit icon for the card (the addon's own PNG), loaded once (outside paint).
bool load_icon(const std::string &icon)
{
    State &s = g();
    if (std::find(s.icons_loaded.begin(), s.icons_loaded.end(), icon) != s.icons_loaded.end())
        return true;
    ov::Result r = ov::load_image(icon, "ui/icons/" + icon + ".png");
    if (r != ov::Result::ok) {
        tlog("card icon %s: %s", icon.c_str(), ov::name(r));
        return false;
    }
    s.icons_loaded.push_back(icon);
    return true;
}

std::string icon_of(std::string_view id) { return "tc_" + std::string(id) + "_lit"; }

// New unlocks at the final result: a card each, or the popup when the card can't show.
void queue_cards(const std::vector<std::string_view> &ids)
{
    State &s = g();
    if (ids.empty())
        return;
    if (!notifications) {
        tlog("notifications off: no card for %zu trophy(ies)", ids.size());
        return;
    }
    if (!cards_available()) {
        tlog("the overlay or HUD slots aren't available: %zu trophy(ies) go to the popup", ids.size());
        s.pending_popup.insert(s.pending_popup.end(), ids.begin(), ids.end());
        return;
    }
    for (std::string_view id : ids) {
        load_icon(icon_of(id));
        s.cards.push(id);
        tlog("card: %.*s queued", int(id.size()), id.data());
    }
}

// NEXT UP: after a counted race that earned nothing, one card for the trophy closest to done (never the popup).
void queue_next_up(bool nothing_new)
{
    State &s = g();
    s.cards.drop_next(); // an earlier race's
    if (!nothing_new || !next_up_card || !notifications || !cards_available())
        return;
    auto n = tc::next_up(s.at_final, s.unlocks, s.dev);
    if (!n) {
        if (detailed_log)
            tlog("next up: no trophy in progress");
        return;
    }
    load_icon("tc_" + std::string(n->id) + "_dim");
    s.next_up_count = n->count;
    s.next_up_target = n->target;
    s.next_up_to_go = n->to_go;
    s.cards.push_next(n->id);
    tlog("card: next up %.*s %d / %d", int(n->id.size()), n->id.data(), n->count, n->target);
}

// Cards not yet shown whole go to the popup (the session ended, or the game went to the menus).
void cards_to_popup(const char *why)
{
    State &s = g();
    auto left = s.cards.drain();
    if (left.empty())
        return;
    tlog("%zu card(s) not shown (%s): they go to the popup", left.size(), why);
    s.pending_popup.insert(s.pending_popup.end(), left.begin(), left.end());
}

// The frame thread's half of the card: runs the queue's clock and hands the paint thread what to draw.
void tick_cards(double dt, bool may_draw)
{
    State &s = g();
    auto shown = s.cards.tick(dt, may_draw);
    CardPaint p;
    p.stamp = std::chrono::steady_clock::now();
    if (shown && shown->next) {
        const tc::Trophy *t = tc::find_trophy(shown->id);
        p.have = t != nullptr;
        p.next = true;
        p.id = "next:" + std::string(shown->id);
        p.name = tc::card_name(shown->id);
        p.line = std::to_string(s.next_up_count) + " / " + std::to_string(s.next_up_target);
        p.right = s.next_up_to_go;
        p.progress = s.next_up_target ? float(s.next_up_count) / float(s.next_up_target) : 0.f;
        p.icon = "tc_" + std::string(shown->id) + "_dim";
        p.icon_ok = std::find(s.icons_loaded.begin(), s.icons_loaded.end(), p.icon) != s.icons_loaded.end();
        p.tier = t ? t->tier : tc::Tier::bronze;
        p.slide = shown->slide;
    } else if (shown) {
        const tc::Trophy *t = tc::find_trophy(shown->id);
        p.have = t != nullptr;
        p.id = std::string(shown->id);
        p.name = tc::card_name(shown->id);
        p.line = tc::card_line(shown->id);
        p.icon = icon_of(shown->id);
        p.icon_ok = std::find(s.icons_loaded.begin(), s.icons_loaded.end(), p.icon) != s.icons_loaded.end();
        p.tier = t ? t->tier : tc::Tier::bronze;
        p.slide = shown->slide;
    }
    std::lock_guard lock(g_paint_mu);
    if (p.have && g_paint.id != p.id && kTestBuild)
        tlog("card: %s on screen", p.id.c_str());
    g_paint = std::move(p);
}

void paint_cabinet(SwoftyPaint *p);

void paint(SwoftyPaint *p, void *)
{
    paint_cabinet(p);
    float w = 0, h = 0;
    ov::size(p, &w, &h);
    hs::Placement at;
    hs::Result got = hs::get(kCardSlot, w, h, at); // no_slot still gives the default placement
    static hs::Result logged = hs::Result::unavailable;
    static bool first = true;
    if (first || got != logged) {
        first = false;
        logged = got;
        tlog("card slot: %s (x %.0f y %.0f w %.0f h %.0f, %s)",
             got == hs::Result::ok ? "found" : got == hs::Result::no_slot ? "no hud.slot record: default place" : "unavailable",
             at.x, at.y, at.w, at.h, at.visible ? "shown" : "switched off");
    }
    if (!at.visible || at.w <= 0 || at.h <= 0)
        return;
    CardPaint v;
    {
        std::lock_guard lock(g_paint_mu);
        v = g_paint;
    }
    bool fresh = v.have && std::chrono::steady_clock::now() - v.stamp < std::chrono::milliseconds(500);
    if (!fresh && !at.editor_open)
        return; // nothing to show, or the frame thread stopped (a load screen): no stale card
    if (!fresh) { // the HUD editor: a sample card to place
        v.name = tc::card_name("maiden_win");
        v.line = tc::card_line("maiden_win");
        v.icon = icon_of("maiden_win");
        v.icon_ok = true;
        v.tier = tc::Tier::bronze;
    }
    tc::CardRes res{g_bold_ok ? std::string_view("tc_bold") : std::string_view(),
                    g_reg_ok ? std::string_view("tc_reg") : std::string_view(), v.icon_ok};
    tc::CardView cv{fresh && v.next ? std::string_view("NEXT UP") : tc::kCardLabel, v.name, v.line, v.icon, v.tier,
                    at.editor_open ? 1.f : v.slide, {}, -1.f};
    if (fresh && v.next) {
        cv.right = v.right;
        cv.progress = v.progress;
    }
    tc::draw_trophy_card(p, at.x, at.y, at.w, at.h, cv, res, at.opacity);
}

// ---- the screen ------------------------------------------------------------------------------------------------

void publish_cabinet()
{
    State &s = g();
    {
        std::lock_guard lock(g_cab_mu);
        g_cab_stamp = std::chrono::steady_clock::now();
    }
    g_cab_in_session = s.session_open;
    if (!s.screen_dirty)
        return;
    s.screen_dirty = false;
    bool preview = dev_switch(kDevPreview);
    auto tiles = tc::season_tiles(s.races, s.facts, s.installed_years, false);
    if (preview) // every other season lit, every fourth gold
        for (size_t k = 0; k < tiles.size(); k++) {
            tiles[k].won = tiles[k].won || k % 2 == 0;
            tiles[k].title = tiles[k].title || k % 4 == 0;
        }
    auto stats = tc::build_stats(s.races, s.laps, s.dev);
    int races = tc::stats_race_count(s.races, s.dev);
    auto tracks = tc::build_tracks(s.races, s.unlocks, s.dev);
    auto cab = std::make_shared<tc::Cabinet>(
        tc::build_cabinet(s.progress, s.unlocks, tiles, preview, stats, races, tracks));
    if (s.dev) // a test build's switches count test races in STATS and TRACKS
        for (auto &sec : cab->sections)
            if (sec.stats || sec.tracks)
                sec.summary += "  (DEV)";
    if (detailed_log || preview) {
        const tc::CabSection *seasons = nullptr;
        for (const auto &sec : cab->sections)
            if (sec.seasons)
                seasons = &sec;
        tlog("cabinet: %d / %d trophies, seasons %d / %d won, stats from %d race(s), %zu track(s)%s", cab->unlocked, cab->total,
             seasons ? seasons->got : 0, seasons ? seasons->total : 0, races, tracks.size(),
             preview ? " (dev preview: every trophy shown unlocked)" : "");
    }
    std::lock_guard lock(g_cab_mu);
    g_cab = std::move(cab);
}

// The cabinet's icons for the overlay (the addon's own PNGs, each referenced by a ui.texture_slice so the launcher
// deploys it). Outside paint, once.
void load_cabinet_icons()
{
    State &s = g();
    if (g_cab_icons || !ov::available())
        return;
    int ok = 0, n = 0;
    auto one = [&](const std::string &icon) {
        n++;
        ok += load_icon(icon);
    };
    for (const tc::Trophy &t : tc::kTrophies) {
        one("tc_" + std::string(t.id) + "_lit");
        one("tc_" + std::string(t.id) + "_dim");
    }
    for (const char *k : {"tc_season_dim", "tc_season_lit", "tc_season_gold"})
        one(k);
    g_cab_icons = ok == n;
    tlog("cabinet icons: %d of %d loaded", ok, n);
    (void)s;
}

// The cabinet, drawn over its host screen while it's open (paint thread). Input is read without taking focus, so the
// game keeps Back.
void paint_cabinet(SwoftyPaint *p)
{
    static tc::CabNav nav;
    static bool was_open = false;
    std::shared_ptr<const tc::Cabinet> cab;
    bool fresh;
    {
        std::lock_guard lock(g_cab_mu);
        cab = g_cab;
        fresh = std::chrono::steady_clock::now() - g_cab_stamp < std::chrono::seconds(2);
    }
    bool open = g_cab_open && !g_cab_in_session && fresh && cab;
    if (!open) {
        was_open = false;
        return;
    }
    if (!was_open) {
        nav = tc::CabNav{};
        was_open = true;
    }
    int count = int(cab->sections.size());
    auto in = ov::input(p);
    float w = 0, h = 0;
    ov::size(p, &w, &h);
    // Keys: without focus the overlay gives key states, not typed repeats, so repeats are made here.
    static tc::KeyRepeat k_left, k_right, k_up, k_down, k_next, k_prev;
    double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    bool shift = in.key_down(VK_SHIFT);
    bool next = k_next.step((in.key_down(VK_TAB) && !shift) || in.key_down(VK_NEXT) || in.key_down('E'), now);
    bool prev = k_prev.step((in.key_down(VK_TAB) && shift) || in.key_down(VK_PRIOR) || in.key_down('Q'), now);
    bool l = k_left.step(in.key_down(VK_LEFT) || in.key_down('A'), now);
    bool r = k_right.step(in.key_down(VK_RIGHT) || in.key_down('D'), now);
    bool u = k_up.step(in.key_down(VK_UP) || in.key_down('W'), now);
    bool d = k_down.step(in.key_down(VK_DOWN) || in.key_down('S'), now);
    if (in.pad_hit(SWOFTY_PAD_RB) || next)
        nav.section(1, count);
    if (in.pad_hit(SWOFTY_PAD_LB) || prev)
        nav.section(-1, count);
    const tc::CabSection &sec = cab->sections[std::clamp(nav.section_index, 0, count - 1)];
    int rows = tc::cabinet_visible_rows(sec), cards = int(sec.cards.size());
    auto step = [&](int dx, int dy) {
        if (sec.stats)
            nav.move_stats(sec, dx, dy);
        else
            nav.move(dx, dy, cards, rows);
    };
    if (in.pad_hit(SWOFTY_PAD_LEFT) || l)
        step(-1, 0);
    if (in.pad_hit(SWOFTY_PAD_RIGHT) || r)
        step(1, 0);
    if (in.pad_hit(SWOFTY_PAD_UP) || u)
        step(0, -1);
    if (in.pad_hit(SWOFTY_PAD_DOWN) || d)
        step(0, 1);
    // The mouse: a click picks a section or a card, or scrolls on the MORE markers; the wheel scrolls when the
    // overlay gives it (it does only to an addon holding focus, which the cabinet doesn't take).
    if (in.clicked(ov::mouse::left) && in.x >= 0) {
        tc::CabHit hit = tc::cabinet_hit(w, h, *cab, nav, in.x, in.y);
        if (hit.kind == tc::CabHit::section && hit.index != nav.section_index)
            nav.section(hit.index - nav.section_index, count);
        else if (hit.kind == tc::CabHit::card && sec.stats)
            nav.card = hit.index;
        else if (hit.kind == tc::CabHit::card)
            nav.move((hit.index % tc::CabNav::kCols) - (nav.card % tc::CabNav::kCols),
                     (hit.index / tc::CabNav::kCols) - (nav.card / tc::CabNav::kCols), cards, rows);
        else if (hit.kind == tc::CabHit::scroll)
            nav.move(0, hit.index * rows, cards, rows);
    }
    if (in.wheel != 0 && !sec.stats)
        nav.move(0, in.wheel > 0 ? -1 : 1, cards, rows);
    tc::CardRes res{g_bold_ok ? std::string_view("tc_bold") : std::string_view(),
                    g_reg_ok ? std::string_view("tc_reg") : std::string_view(), true};
    tc::draw_cabinet(p, w, h, *cab, nav, res, g_cab_icons);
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
        append_line(path, tc::title_line(si, id, season->year));
        if (id != "none")
            s.facts.titles.push_back(id);
        if (id == "world_champion")
            s.facts.driver_titles.push_back({key, si, season->year});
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
    if (!career) {
        c.season_year = tc::season_year_for(false, 0, s.facts_now.package_season, s.facts_now.content,
                                            s.facts_now.setup_mode, kStockYear);
    } else if (!c.season_year) {
        c.season_year = tc::season_year_for(true, 0, s.facts_now.package_season, s.facts_now.content,
                                            s.facts_now.setup_mode, kStockYear);
    }
    tlog("season: %d (%s)", c.season_year,
         career                              ? "the career's year"
         : s.facts_now.package_season        ? "the season box's content package"
         : !s.facts_now.content.empty()      ? "unknown: the box's package names no year"
         : s.facts_now.setup_mode.empty()    ? "unknown: no setup mode"
         : s.facts_now.setup_mode == "f1_26" ? "the stock 2026 box (setup mode f1_26)"
                                             : "the stock box");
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

void settle_final();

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
        s.gate.reset();
        s.settled_final = false;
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
    if (!s.settled_final && !snap.replay)
        if (auto cars = tc::gate_cars(snap); cars && s.gate.feed(*cars, s.clock))
            settle_final();
}

void correct_at_end();

void settle(int64_t why)
{
    State &s = g();
    if (!s.begun)
        return;
    if (why == 1) {
        s.tracker.restart();
        if (s.settled_final)
            tlog("restart after the final result: the race stays counted");
        else
            tlog("restart: this attempt is thrown away");
        s.begun = false; // the restarted session begins afresh on its first frame
        s.settled_final = false;
        s.cards.drop_next(); // don't carry it into the new attempt
        return;
    }
    if (s.settled_final) {
        correct_at_end();
        s.begun = false;
        s.settled_final = false;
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

// The result is final (every racer classified and the player's result steady): the race settles now, and its
// unlocks get cards during the celebration.
void settle_final()
{
    State &s = g();
    s.settled_final = true;
    s.final_race = SIZE_MAX;
    s.tracker.mark_final();
    auto out = s.tracker.settle();
    tlog("gate: the result is final");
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
    s.final_race = s.races.size() - 1;
    if (s.storage_ok) {
        auto res = append_line(kRaces, tc::to_line(r));
        if (res != st::Result::ok)
            tlog("saving the race failed (%s): it counts for this session only", st::name(res));
    }
    tlog("race counted at the final result: %c, %s, team %s, season '%s', grid P%d -> P%d (status %d), led %d/%d, "
         "FL %s, wet %s, clean %s, teammate %c, rivals out %d, P%d a lap from the end, %.1f km%s",
         char(r.mode), r.track.c_str(), r.team.c_str(), r.season_key.c_str(), r.grid, r.finish_pos, int(r.status),
         r.laps_led, r.laps, r.fastest_lap ? "yes" : "no", r.wet ? "yes" : "no", r.clean ? "yes" : "no", r.beat_teammate,
         r.others_out, r.p_penultimate, r.length_km, r.dev ? " [dev]" : "");
    auto fresh = rederive(("race:" + r.date + ":" + r.track).c_str(), s.dev);
    s.at_final = tc::derive(s.races, s.laps, s.facts, s.dev);
    queue_cards(fresh);
    queue_next_up(fresh.empty());
}

// session.end after a final-result settle: the result is read again. A change rewrites the race's line, takes
// back any trophy that no longer holds, and adds any it now earns (those go to the popup).
void correct_at_end()
{
    State &s = g();
    if (s.final_race >= s.races.size())
        return; // the race didn't count at its final result
    auto out = s.tracker.settle();
    auto r = std::get_if<tc::RaceRecord>(&out);
    if (!r) {
        tlog("session end: the race no longer reads as counted (%s); the final result stands",
             tc::name(std::get<tc::NotCounted>(out)));
        return;
    }
    std::string was = tc::to_line(s.races[s.final_race]), now = tc::to_line(*r);
    if (was == now) {
        if (detailed_log)
            tlog("session end: the result is unchanged");
        return;
    }
    tlog("correction: the result changed at session end: grid P%d -> P%d (status %d), clean %s, rivals out %d",
         r->grid, r->finish_pos, int(r->status), r->clean ? "yes" : "no", r->others_out);
    s.races[s.final_race] = *r;
    if (s.storage_ok) {
        std::string text = read_file(kRaces);
        size_t at = text.rfind(was);
        if (at != std::string::npos) {
            text.replace(at, was.size(), now);
            auto res = st::write(kRaces, text);
            tlog("correction: races.csv rewritten (%s)", st::name(res));
        } else {
            tlog("correction: the race's line wasn't found in races.csv; the change counts for this session only");
        }
    }
    auto at_end = tc::derive(s.races, s.laps, s.facts, s.dev);
    tc::Revision rev = tc::revise(s.at_final, at_end);
    const std::string source = "race:" + r->date + ":" + r->track;
    for (std::string_view id : rev.revoked)
        if (tc::revocable(std::span<const std::string_view>(&id, 1), s.unlocks, source).empty())
            tlog("correction: %.*s no longer holds, but it was earned before this race, so it stays", int(id.size()),
                 id.data());
    auto revoke = [&](std::string_view id) {
        s.cards.remove(id);
        s.pending_popup.erase(std::remove(s.pending_popup.begin(), s.pending_popup.end(), id), s.pending_popup.end());
        s.unlocks.erase(std::remove_if(s.unlocks.begin(), s.unlocks.end(), [&](const tc::Unlock &u) { return u.id == id; }),
                        s.unlocks.end());
        if (s.storage_ok) {
            std::string text = read_file(kTrophiesFile);
            auto res = st::write(kTrophiesFile, tc::without_unlock(text, id));
            tlog("correction: revoked %.*s (it no longer holds; trophies.csv %s)", int(id.size()), id.data(),
                 st::name(res));
        }
    };
    for (std::string_view id : tc::revocable(rev.revoked, s.unlocks, source))
        revoke(id);
    if (tc::hall_of_fame_lost(at_end, s.unlocks, source, s.dev))
        revoke("hall_of_fame");
    s.cards.drop_next(); // its count came from the result before the correction
    auto fresh = rederive(("race:" + r->date + ":" + r->track).c_str(), s.dev);
    s.pending_popup.insert(s.pending_popup.end(), fresh.begin(), fresh.end());
    s.screen_dirty = true;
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
        if (!s.pending_popup.empty() && !s.session_open)
            show_popup("back in the menus");
    }
    load_card_fonts();
    if (!s.slot_named && cards_available()) // the HUD editor's name for the slot: lang refresh runs on this thread
        s.slot_named = hs::declare(kCardSlot) == hs::Result::ok;
    bool may_draw = false;
    if (s.session_open && live::available())
        if (auto ls = live::session())
            may_draw = tc::card_may_draw(live::hud_visible(*ls).value_or(false), uint8_t(live::hud_hidden_by(*ls)));
    tick_cards(dt, may_draw);
    if (s.clock >= s.next_career) {
        s.next_career = s.clock + kCareerEvery;
        career_tick();
    }
    if (kTestBuild && s.clock >= s.next_state) {
        s.next_state = s.clock + kStateEvery;
        tlog("state: session %s, begun %s, final %s, cards %zu, pending popup %zu, races %zu, laps led %zu, unlocks %zu",
             s.session_open ? "open" : "closed", s.begun ? "yes" : "no", s.settled_final ? "yes" : "no", s.cards.size(),
             s.pending_popup.size(), s.races.size(), s.laps.size(), s.unlocks.size());
    }
    load_cabinet_icons();
    publish_cabinet();
}

void on_session_start(const SwoftyEvent *, void *)
{
    State &s = g();
    std::lock_guard lock(s.mu);
    s.session_open = true;
    s.begun = false;
    s.session_started_at = s.clock;
    g_cab_open = false;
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
    cards_to_popup("session unload");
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

// The seasons a player has: every content package's year, the base game's own, and 2026 when the player owns it.
void refresh_installed_years()
{
    State &s = g();
    std::vector<int> years{kStockYear};
#if __has_include(<swofty/record.hpp>)
    for (const auto &ref : swofty::content::packages.all())
        if (auto pkg = swofty::content::packages.get(ref); pkg && pkg->season > 0)
            years.push_back(pkg->season);
    if (swofty::content::owned("f1_2026") == swofty::content::Ownership::owned)
        years.push_back(2026);
#endif
    std::sort(years.begin(), years.end());
    years.erase(std::unique(years.begin(), years.end()), years.end());
    if (years != s.installed_years) {
        s.installed_years = years;
        s.screen_dirty = true;
        std::string list;
        for (int y : years)
            list += (list.empty() ? "" : " ") + std::to_string(y);
        tlog("seasons installed: %s", list.c_str());
    }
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
    if (const auto &sv = ctx.session())
        f.setup_mode = sv->setup_mode;
    if (!f.content.empty())
        if (auto pkg = swofty::content::packages.get(swofty::content::packages[f.content]); pkg && pkg->season > 0)
            f.package_season = pkg->season;
    s.facts_now = f;
    refresh_installed_years();
    tlog("session context: mode %s, content '%s' (season %s), setup mode '%s', career year %d, room %s", f.mode.c_str(),
         f.content.c_str(), f.package_season ? std::to_string(*f.package_season).c_str() : "none",
         f.setup_mode.c_str(), f.career_year, f.in_room ? "yes" : "no");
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
    refresh_installed_years();
    if (cards_available())
        load_icon(icon_of("maiden_win")); // the HUD editor's sample card
    tlog("card: overlay %s, HUD slots %s", ov::available() ? "on" : "off", hs::available() ? "on" : "off");
    auto check = [](const char *what, ev::Result r) {
        if (r != ev::Result::ok)
            tlog("%s not registered (%d)", what, int(r));
    };
    check("frame callback", ev::on_frame(frame));
    if (ov::available()) {
        ov::Result pr = ov::on_paint(paint);
        if (pr != ov::Result::ok)
            tlog("card paint callback not registered (%s): unlocks go to the popup", ov::name(pr));
    }
    check("session.start", ev::subscribe(SWOFTY_EVENT_SESSION_START, on_session_start));
    check("session.end", ev::subscribe(SWOFTY_EVENT_SESSION_END, on_session_end));
    check("session.unload", ev::subscribe(SWOFTY_EVENT_SESSION_UNLOAD, on_session_unload));
    check("flow.state", ev::subscribe(SWOFTY_EVENT_FLOW_STATE, on_flow_state));
#if __has_include(<swofty/record.hpp>)
    check("session.start context", ev::on("session.start").after(on_session_context));
    // the cabinet's host screen: our route opens it, any other route (its Back) closes it
    check("ui.route.open", ev::on<swofty::ui::events::RouteOpen>().after(
                               [](const swofty::ui::events::RouteOpen &e, const ev::Context &) {
                                   static tc::CabinetOpen state;
                                   bool was = g_cab_open;
                                   if (!was)
                                       state.close(); // a session start closed it meanwhile
                                   state.route(e.route());
                                   bool now = state.open();
                                   g_cab_open = now;
                                   if (now != was)
                                       tlog("cabinet %s (route %.*s)", now ? "opened" : "closed",
                                            int(e.route().size()), e.route().data());
                               }));
    check("ui.screen.built", ev::on<swofty::ui::events::ScreenBuilt>().after(
                                 [](const swofty::ui::events::ScreenBuilt &e, const ev::Context &) {
                                     // logged only: whether a build means "opened" is checked in the PC test
                                     if (kTestBuild && e.screen().find("trophy_cabinet") != std::string_view::npos)
                                         tlog("screen built: %.*s (cabinet %s)", int(e.screen().size()),
                                              e.screen().data(), g_cab_open ? "open" : "closed");
                                 }));
#else
    tlog("session context: this build has no typed events, so rooms and the season box aren't read");
#endif
}

SWOFTY_ADDON()
