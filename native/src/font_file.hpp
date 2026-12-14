// The game font loader's safety check, from Teammate Tracker 2.0.1 (same author): finds a TrueType/OpenType font
// inside a game .font resource and validates it before the overlay parses it.
#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

namespace tc {

// ---- Font validation ----

// Finds a TrueType/OpenType font inside a resource's bytes (the game's .font may wrap one) and checks
// it before anything parses it: a sane table count, every table inside the bytes, and the tables a
// font needs. Returns the font's offset and length, or none. stb_truetype trusts these fields, so a
// wrong match here could crash the game.
inline std::optional<std::pair<size_t, size_t>> find_sfnt(std::string_view b)
{
    auto u16 = [&](size_t at) { return uint32_t((unsigned char)b[at]) << 8 | (unsigned char)b[at + 1]; };
    auto u32 = [&](size_t at) { return u16(at) << 16 | u16(at + 2); };
    auto check = [&](size_t start) -> std::optional<std::pair<size_t, size_t>> {
        if (start + 12 > b.size())
            return std::nullopt;
        uint32_t version = u32(start);
        if (version != 0x00010000u && version != 0x4F54544Fu && version != 0x74727565u)
            return std::nullopt;
        uint32_t n = u16(start + 4);
        if (n < 1 || n > 64)
            return std::nullopt;
        uint32_t sr = 16;
        while (sr * 2 <= n * 16)
            sr *= 2;
        if (u16(start + 6) != sr)
            return std::nullopt;
        uint64_t dir_end = 12 + 16ull * n;
        if (start + dir_end > b.size())
            return std::nullopt;
        uint64_t avail = b.size() - start, end = dir_end;
        bool cmap = false, head = false, hhea = false, hmtx = false, maxp = false, glyf = false, loca = false, cff = false;
        for (uint32_t i = 0; i < n; i++) {
            size_t rec = start + 12 + 16 * i;
            std::string_view tag = b.substr(rec, 4);
            uint64_t off = u32(rec + 8), len = u32(rec + 12);
            if (off < dir_end || off + len > avail)
                return std::nullopt;
            end = std::max(end, off + len);
            cmap |= tag == "cmap"; head |= tag == "head"; hhea |= tag == "hhea"; hmtx |= tag == "hmtx";
            maxp |= tag == "maxp"; glyf |= tag == "glyf"; loca |= tag == "loca"; cff |= tag == "CFF ";
        }
        if (!(cmap && head && hhea && hmtx && maxp && ((glyf && loca) || cff)))
            return std::nullopt;
        return std::make_pair(start, size_t(end));
    };
    if (auto r = check(0))
        return r;
    static const std::string_view kMagic[] = {std::string_view("\x00\x01\x00\x00", 4), "OTTO", "true"};
    for (std::string_view magic : kMagic)
        for (size_t at = b.find(magic, 1); at != std::string_view::npos; at = b.find(magic, at + 1))
            if (auto r = check(at))
                return r;
    return std::nullopt;
}

} // namespace tc
