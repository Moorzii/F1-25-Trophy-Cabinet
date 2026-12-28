// Renders the cabinet with the real cabinet_draw.hpp and the cairo stand-in, to compare with the mockup.
// Usage: render_cabinet <out_wins.png> <out_seasons.png> [background.png]
#include "cabinet_draw.hpp"

#include <cstdio>
#include <dirent.h>

namespace ov = swofty::overlay;

static cairo_surface_t *frame_with(const char *bg)
{
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1920, 1080);
    cairo_t *c = cairo_create(surf);
    if (bg) {
        cairo_surface_t *img = cairo_image_surface_create_from_png(bg);
        // a cheap blur: down to 1/16, back up
        int w = cairo_image_surface_get_width(img), h = cairo_image_surface_get_height(img);
        cairo_surface_t *sm = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 120, 68);
        cairo_t *sc = cairo_create(sm);
        cairo_scale(sc, 120.0 / w, 68.0 / h);
        cairo_set_source_surface(sc, img, 0, 0);
        cairo_paint(sc);
        cairo_scale(c, 16, 15.9);
        cairo_set_source_surface(c, sm, 0, 0);
        cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
        cairo_paint(c);
    } else {
        cairo_set_source_rgb(c, 0.1, 0.05, 0.06);
        cairo_paint(c);
    }
    cairo_destroy(c);
    return surf;
}

int main(int argc, char **argv)
{
    DIR *d = opendir("ui/icons");
    while (dirent *e = d ? readdir(d) : nullptr) {
        std::string n = e->d_name;
        if (n.size() > 4 && n.substr(n.size() - 4) == ".png")
            ov::load_image(n.substr(0, n.size() - 4), "ui/icons/" + n);
    }
    std::array<tc::Progress, tc::kTrophyCount> b{};
    for (size_t i = 0; i < tc::kTrophyCount; i++) {
        b[i].id = tc::kTrophies[i].id;
        b[i].target = tc::kTrophies[i].target;
    }
    auto un = [&](std::string_view id) {
        for (auto &p : b)
            if (p.id == id)
                p.unlocked = true;
    };
    for (auto id : {"maiden_win", "hat_trick", "phoenix", "rain_master", "grand_slam", "lights_to_flag", "clean_sheet",
                    "monaco_crown", "globetrotter", "centurion", "iron_man", "charge", "teammate_destroyer",
                    "world_champion"})
        un(id);
    b[1].count = 4;
    b[2].count = 4;
    std::vector<tc::Unlock> u{{"hat_trick", "2026-12-14", "race:2026-12-14:brazil", false},
                              {"maiden_win", "2026-12-13", "race:2026-12-13:melbourne", false},
                              {"phoenix", "2026-12-14", "race:2026-12-14:monaco", false},
                              {"rain_master", "2026-12-14", "race:2026-12-14:spa", false}};
    std::vector<tc::SeasonTile> seasons;
    for (int y = 2026; y >= 2008; y--)
        seasons.push_back({y, y == 2026 || y == 2025 || y == 2021 || y == 2017 || y == 2012 || y == 2008, y == 2025});
    std::vector<tc::RaceRecord> rs;
    const char *tracks[] = {"silverstone", "brazil", "monza", "spa_francorchamps", "silverstone", "brazil", "suzuka", "melbourne", "texas", "monaco", "bahrain", "imola", "zandvoort"};
    for (int i = 0; i < 48; i++) {
        tc::RaceRecord r;
        r.date = "2026-12-14";
        r.track = tracks[i % 13];
        r.team = i % 3 ? "ferrari_26" : "mclaren_26";
        r.grid = i % 5 == 0 ? 1 : 4;
        r.finish_pos = i % 3 == 0 ? 1 : i % 3 == 1 ? 3 : 8;
        r.laps = 10;
        r.fastest_lap = i % 4 == 0;
        r.wet = i % 9 == 0;
        r.length_km = 71;
        rs.push_back(r);
    }
    std::vector<tc::LapLed> laps;
    for (int i = 0; i < 212; i++)
        laps.push_back({false, "2026-12-14", "s" + std::to_string(i / 10), i % 10});
    auto groups = tc::build_stats(rs, laps, false);
    std::vector<tc::Unlock> wu{{"rain_master", "2026-12-17", "race:2026-12-14:brazil", false},
                               {"hat_trick", "2026-12-14", "race:2026-12-14:brazil", false},
                               {"constructors_champion", "2026-12-14", "race:2026-12-14:silverstone", false},
                               {"teammate_destroyer", "2026-12-14", "race:2026-12-14:silverstone", false},
                               {"last_lap_hero", "2026-12-14", "race:2026-12-14:silverstone", false},
                               {"maiden_win", "2026-12-14", "race:2026-12-14:silverstone", false}};
    tc::Cabinet cab = tc::build_cabinet(b, u, seasons, false, groups, 48, tc::build_tracks(rs, wu, false));
    tc::CardRes res{"tc_bold", "tc_reg", true};
    const char *bg = argc > 3 ? argv[3] : nullptr;

    cairo_surface_t *s1 = frame_with(bg);
    cairo_t *c1 = cairo_create(s1);
    tc::CabNav n;
    n.section(5, 8); // CAREER: CONSTRUCTORS' CHAMPION wraps
    n.move(0, 1, 5, 2);
    tc::draw_cabinet(c1, 1920, 1080, cab, n, res, true);
    cairo_surface_write_to_png(s1, argv[1]);

    cairo_surface_t *s2 = frame_with(bg);
    cairo_t *c2 = cairo_create(s2);
    tc::CabNav m;
    m.section(-3, 10);
    m.move(1, 0, 19, 3);
    m.move(0, 1, 19, 3);
    m.move(0, 1, 19, 3);
    m.move(0, 1, 19, 3);
    tc::draw_cabinet(c2, 1920, 1080, cab, m, res, true);
    cairo_surface_write_to_png(s2, argv[2]);
    for (int which = 0; which < 2; which++) {
        cairo_surface_t *s3 = frame_with(bg);
        cairo_t *c3 = cairo_create(s3);
        tc::CabNav k;
        k.section(-1, 10);
        if (which == 1)
            for (int i = 0; i < 3; i++)
                k.move_stats(cab.sections.back(), 0, 1); // 0 -> 4 -> 8 -> 9: BEST TRACK
        else
            k.move_stats(cab.sections.back(), 1, 0); // WINS
        tc::draw_cabinet(c3, 1920, 1080, cab, k, res, true);
        cairo_surface_write_to_png(s3, which ? "build/cabinet_stats_fav.png" : "build/cabinet_stats.png");
    }
    {
        cairo_surface_t *s5 = frame_with(bg);
        cairo_t *c5 = cairo_create(s5);
        tc::CabNav t;
        t.section(-2, 10);
        t.move(1, 0, int(cab.sections[8].cards.size()), 3);
        tc::draw_cabinet(c5, 1920, 1080, cab, t, res, true);
        cairo_surface_write_to_png(s5, "build/cabinet_tracks.png");
    }
    tc::Cabinet empty = tc::build_cabinet(b, u, seasons, false, tc::build_stats({}, {}, false), 0);
    cairo_surface_t *s4 = frame_with(bg);
    cairo_t *c4 = cairo_create(s4);
    tc::CabNav e;
    e.section(-2, 10);
    tc::draw_cabinet(c4, 1920, 1080, empty, e, res, true);
    cairo_surface_write_to_png(s4, "build/cabinet_stats_empty.png");
    std::printf("%s %s + stats\n", argv[1], argv[2]);
}
