// Renders the trophy card at a few slide values onto a 1920x1080 frame (the default slot), to check its layout.
// Usage: render_card <out.png> [background.png]
#include "card_draw.hpp"
#include "present.hpp"

#include <cstdio>

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "build/card_preview.png";
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1920, 1080);
    cairo_t *c = cairo_create(surf);
    if (argc > 2) {
        cairo_surface_t *bg = cairo_image_surface_create_from_png(argv[2]);
        double sx = 1920.0 / cairo_image_surface_get_width(bg), sy = 1080.0 / cairo_image_surface_get_height(bg);
        cairo_save(c);
        cairo_scale(c, sx, sy);
        cairo_set_source_surface(c, bg, 0, 0);
        cairo_paint(c);
        cairo_restore(c);
    } else {
        cairo_pattern_t *g = cairo_pattern_create_linear(0, 0, 0, 1080);
        cairo_pattern_add_color_stop_rgb(g, 0, 0.35, 0.40, 0.45);
        cairo_pattern_add_color_stop_rgb(g, 1, 0.12, 0.13, 0.15);
        cairo_set_source(c, g);
        cairo_paint(c);
    }
    namespace ov = swofty::overlay;
    tc::CardRes res{"tc_bold", "tc_reg", true};
    const char *ids[] = {"grand_slam", "last_lap_hero", "teammate_destroyer"};
    float slides[] = {1.0f, 1.0f, 0.5f};
    const bool next_only = argc > 3; // any third argument: just the NEXT UP card, in its real place
    for (int k = 0; k < 3 && !next_only; k++) {
        std::string icon = std::string("tc_") + ids[k] + "_lit";
        ov::load_image(icon, "ui/icons/" + icon + ".png");
        std::string name = tc::card_name(ids[k]), line = tc::card_line(ids[k]);
        tc::CardView v{tc::kCardLabel, name, line, icon, tc::find_trophy(ids[k])->tier, slides[k], {}, -1.f};
        float x = tc::kSlotX * 1920, y = tc::kSlotY * 1080 - k * 140.f, w = tc::kSlotW * 1920, h = tc::kSlotH * 1080;
        tc::draw_trophy_card(c, x, y, w, h, v, res);
    }
    { // the 1.2 NEXT UP card, above the others
        std::string icon = "tc_double_digits_dim";
        ov::load_image(icon, "ui/icons/" + icon + ".png");
        std::string name = tc::card_name("double_digits");
        tc::CardView v{"NEXT UP", name, "8 / 10", icon, tc::find_trophy("double_digits")->tier, 1.f, "2 TO GO", 0.8f};
        float x = tc::kSlotX * 1920, y = tc::kSlotY * 1080 - (next_only ? 0.f : 3 * 140.f), w = tc::kSlotW * 1920, h = tc::kSlotH * 1080;
        tc::draw_trophy_card(c, x, y, w, h, v, res);
    }
    cairo_surface_write_to_png(surf, out);
    std::printf("%s\n", out);
    return 0;
}
