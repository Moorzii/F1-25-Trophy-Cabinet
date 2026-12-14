// Host stand-in for swofty/overlay.hpp: the calls card_draw.hpp makes, drawn with cairo, so the card's geometry
// can be checked as a PNG without the game. Fonts are DejaVu Sans (bold for a font id containing "bold").
#pragma once
#include <cairo/cairo.h>

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace swofty::overlay {

using Paint = cairo_t;
namespace align {
inline constexpr uint32_t left = 0, center = 1, right = 2, top = 32, middle = 4, bottom = 8, baseline = 16;
}

struct TextStyle {
    float size = 16;
    uint32_t rgba = 0xffffffff;
    uint32_t align = 0;
    std::string_view font;
    float tracking = 0;
};

inline std::map<std::string, std::string> &images()
{
    static std::map<std::string, std::string> m;
    return m;
}
inline std::vector<float> &opacity()
{
    static std::vector<float> o{1.f};
    return o;
}

inline void set(cairo_t *c, uint32_t rgba)
{
    cairo_set_source_rgba(c, (rgba >> 24 & 255) / 255.0, (rgba >> 16 & 255) / 255.0, (rgba >> 8 & 255) / 255.0,
                          (rgba & 255) / 255.0 * opacity().back());
}

inline void rect(Paint *c, float x, float y, float w, float h, uint32_t rgba)
{
    set(c, rgba);
    cairo_rectangle(c, x, y, w, h);
    cairo_fill(c);
}

inline void font(cairo_t *c, const TextStyle &t)
{
    bool bold = t.font.find("bold") != std::string_view::npos;
    // the game's fonts when installed on the host (tools/card/README: extracted from the player's install)
    cairo_select_font_face(c, bold ? "Formula1-TV-600_Bold_ Win 0" : "Formula1_CyrGrk-Displ Win 0", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(c, t.size);
}

inline void measure(const Paint *pc, const TextStyle &t, std::string_view s, float *w, float *h)
{
    cairo_t *c = const_cast<cairo_t *>(pc);
    font(c, t);
    cairo_text_extents_t e;
    std::string str(s);
    cairo_text_extents(c, str.c_str(), &e);
    *w = float(e.x_advance);
    *h = t.size;
}

inline void text(Paint *c, float x, float y, const TextStyle &t, std::string_view s)
{
    float w = 0, h = 0;
    measure(c, t, s, &w, &h);
    font(c, t);
    set(c, t.rgba);
    if (t.align & align::center)
        x -= w / 2;
    else if (t.align & align::right)
        x -= w;
    cairo_font_extents_t fe;
    cairo_font_extents(c, &fe);
    if (t.align & align::middle)
        y += float(fe.ascent - fe.descent) / 2 * 0.9f;
    else if (t.align & align::top)
        y += float(fe.ascent);
    std::string str(s);
    cairo_move_to(c, x, y);
    cairo_show_text(c, str.c_str());
}

enum class Result { ok, unavailable };
inline Result load_image(std::string_view id, std::string_view file)
{
    images()[std::string(id)] = std::string(file);
    return Result::ok;
}

inline Result image(Paint *c, std::string_view id, float x, float y, float w, float h, uint32_t tint = 0xffffffff)
{
    auto it = images().find(std::string(id));
    if (it == images().end())
        return Result::unavailable;
    cairo_surface_t *img = cairo_image_surface_create_from_png(it->second.c_str());
    cairo_save(c);
    cairo_translate(c, x, y);
    cairo_scale(c, w / cairo_image_surface_get_width(img), h / cairo_image_surface_get_height(img));
    cairo_set_source_surface(c, img, 0, 0);
    cairo_paint_with_alpha(c, opacity().back() * (tint & 255) / 255.0);
    cairo_restore(c);
    cairo_surface_destroy(img);
    return Result::ok;
}

inline void rect_outline(Paint *c, float x, float y, float w, float h, float th, uint32_t rgba)
{
    set(c, rgba);
    cairo_set_line_width(c, th);
    cairo_rectangle(c, x + th / 2, y + th / 2, w - th, h - th);
    cairo_stroke(c);
}

inline void circle_outline(Paint *c, float cx, float cy, float r, float th, uint32_t rgba)
{
    set(c, rgba);
    cairo_set_line_width(c, th);
    cairo_new_sub_path(c);
    cairo_arc(c, cx, cy, r, 0, 6.2831853);
    cairo_stroke(c);
}

inline void size(const Paint *pc, float *w, float *h)
{
    cairo_surface_t *s = cairo_get_target(const_cast<cairo_t *>(pc));
    *w = float(cairo_image_surface_get_width(s));
    *h = float(cairo_image_surface_get_height(s));
}

inline void push_opacity(Paint *, float o) { opacity().push_back(opacity().back() * o); }
inline void pop_opacity(Paint *) { opacity().pop_back(); }

} // namespace swofty::overlay
