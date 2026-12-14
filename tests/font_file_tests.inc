// Task 8: the game-font check (from Teammate Tracker 2.0.1, same author).
#include "font_file.hpp"

namespace ff {
using tc::find_sfnt;
static void put32(std::string &b, size_t at, uint32_t v)
{
    for (int i = 0; i < 4; i++)
        b[at + i] = char((v >> (24 - 8 * i)) & 0xff);
}
static void put16(std::string &b, size_t at, uint16_t v)
{
    b[at] = char(v >> 8);
    b[at + 1] = char(v & 0xff);
}

// A minimal TrueType header: 6 tables (cmap head hhea hmtx maxp glyf/loca or CFF), each 16 bytes long.
static std::string make_font(bool cff)
{
    const char *tags_tt[] = {"cmap", "glyf", "head", "hhea", "hmtx", "loca", "maxp"};
    const char *tags_cff[] = {"CFF ", "cmap", "head", "hhea", "hmtx", "maxp"};
    const char *const *tags = cff ? tags_cff : tags_tt;
    uint16_t n = cff ? 6 : 7;
    size_t dir = 12 + 16 * n;
    std::string b(dir + 16 * n, '\0');
    put32(b, 0, cff ? 0x4F54544Fu : 0x00010000u);
    put16(b, 4, n);
    uint16_t sr = 16;
    while (sr * 2 <= n * 16)
        sr *= 2;
    put16(b, 6, sr);
    for (uint16_t i = 0; i < n; i++) {
        b.replace(12 + 16 * i, 4, tags[i], 4);
        put32(b, 12 + 16 * i + 8, uint32_t(dir + 16 * i));
        put32(b, 12 + 16 * i + 12, 16);
    }
    return b;
}

} // namespace ff

TEST(sfnt_whole_font)
{
    std::string f = ff::make_font(false);
    auto r = ff::find_sfnt(f);
    CHECK(r && r->first == 0 && r->second == f.size());
    auto c = ff::find_sfnt(ff::make_font(true));
    CHECK(c && c->first == 0);
}

TEST(sfnt_after_wrapper_with_decoy)
{
    std::string wrapper(40, '\x7f');
    wrapper.replace(8, 4, std::string("\x00\x01\x00\x00", 4)); // a decoy match: garbage table count
    std::string f = ff::make_font(false);
    std::string all = wrapper + f + std::string(20, '\x11');
    auto r = ff::find_sfnt(all);
    CHECK(r && r->first == 40 && r->second == f.size());
}

TEST(sfnt_rejects_out_of_range_tables)
{
    std::string f = ff::make_font(false);
    ff::put32(f, 12 + 8, 0x7fffffff); // first table's offset far past the end
    CHECK(!ff::find_sfnt(f));
    std::string g = ff::make_font(false);
    ff::put16(g, 4, 900); // absurd table count
    CHECK(!ff::find_sfnt(g));
    std::string h = ff::make_font(false);
    h.replace(12 + 16 * 6, 4, "zzzz", 4); // no maxp
    CHECK(!ff::find_sfnt(h));
    CHECK(!ff::find_sfnt(std::string(64, '\0')));
}

