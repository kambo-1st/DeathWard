#pragma once
#include "raylib.h"
#include <array>
#include <string_view>

namespace dw::hudIcons {
// Same grid as the health pips. A dot leaves the world visible through the icon.
struct Icon {
    std::array<std::string_view,6> rows;
    std::array<Color,4> palette;
    constexpr Color pixel(int x,int y) const {
        const char cell=rows[y][x];
        return cell=='.' ? Color{} : palette[cell-'1'];
    }
};

inline constexpr Color Shadow{56,19,14,191};
inline constexpr Icon Dash{
    {"11..22..",
     ".11..22.",
     "..11..22",
     "..11..22",
     ".11..22.",
     "11..22.."},
    {{{255,194,88,255},{255,244,211,255}}}};

inline constexpr Icon Coin{
    {"..1111..",
     ".112223.",
     ".123123.",
     ".223123.",
     ".322223.",
     "..3333.."},
    {{{255,241,144,255},{255,192,50,255},{190,108,26,255}}}};

inline constexpr Icon Key{
    {".11.....",
     "1..1....",
     "1..11111",
     "2..22222",
     ".22..2.2",
     ".....3.3"},
    {{{243,250,255,255},{173,207,224,255},{105,146,170,255}}}};
inline constexpr Icon GoldenKey{Key.rows,Coin.palette};

inline constexpr Icon Dynamite{
    {"......4.",
     "...22444",
     "..12234.",
     ".1223...",
     "1223....",
     ".33....."},
    {{{255,127,83,255},{234,60,54,255},{145,37,35,255},{255,211,70,255}}}};
} // namespace dw::hudIcons
