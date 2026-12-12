// SPDX-License-Identifier: GPL-3.0-only
// Port of Benn's BMW-iD7-CarPlay-Cards-Pro v22 speed_hud.js (8128493a).
// https://github.com/EMUHUME/BMW-iD7-CarPlay-Cards-Pro
#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace woc {
namespace speed_card {

constexpr int width = 296, height = 96, x = 452 - width / 2, y = 328;
constexpr int base_y = 75, digit_gap = -2, unit_gap = 6;

inline int kmh(const uint8_t *data, size_t length)
{
    if (!data || length < 2)
        return -1;
    const unsigned raw = (unsigned(data[0]) << 8) | data[1];
    const int value = (raw + 32) / 64;
    return value <= 999 ? value : -1;
}

struct Glyph {
    int w, h, baseline;
    const unsigned char *pixels;
};

#include "speed_glyphs.inc"

inline void composite(std::vector<uint8_t> &out, int left, const Glyph &g)
{
    for (int row = 0; row < g.h; ++row) {
        const int dy = base_y - g.baseline + row;
        if (dy < 0 || dy >= height)
            continue;
        for (int col = 0; col < g.w; ++col) {
            const int dx = left + col;
            const uint8_t *src = g.pixels + (row * g.w + col) * 4;
            if (dx < 0 || dx >= width || !src[3])
                continue;
            uint8_t *dst = &out[(dy * width + dx) * 4];
            const double sa = src[3] / 255.0, da = dst[3] / 255.0 * (1 - sa);
            for (int c = 0; c < 3; ++c)
                dst[c] = std::round((src[c] * sa + dst[c] * da) / (sa + da));
            dst[3] = std::round((sa + da) * 255);
        }
    }
}

inline std::vector<uint8_t> render(int value)
{
    if (value < 0 || value > 999)
        return {};
    const std::string digits = std::to_string(value);
    const Glyph &unit = glyphs[10];
    int total = unit.w + unit_gap - digit_gap;
    for (char digit : digits)
        total += glyphs[digit - '0'].w + digit_gap;
    int left = (int)std::floor((width - total) / 2.0);
    std::vector<uint8_t> out(width * height * 4);
    for (char digit : digits) {
        const Glyph &g = glyphs[digit - '0'];
        composite(out, left, g);
        left += g.w + digit_gap;
    }
    composite(out, left + unit_gap - digit_gap, unit);
    return out;
}

}  // namespace speed_card
}  // namespace woc
