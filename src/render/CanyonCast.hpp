#pragma once
#include "combat/Monsters.hpp"
#include <raylib.h>
#include <array>

namespace dw::canyonCast {
// Later floor rigs and their attached pack meshes. Radius normalizes the
// authored span at the ordinary size. Champion and status scaling still
// come from the live actor. Light is applied only to the neutral pose.
enum class Body { Coat, Jacket, Hawk, Honey, Bumble, Bull, Rat, Digger, Beetle,
                  BrownHare, WhiteHare, PaleSpider, Beacon, Stack, Drum, Bud };
enum class Gear { None, Sack, Box, Chain, Eggs, Hive, Shield, Mask, Jug, Bones };
struct Outfit {
    MonsterId id;
    Body body;
    Gear gear;
    float radius, span;
    Color tint;
    float light;
    bool fixed() const { return body==Body::Beacon || body==Body::Stack || body==Body::Drum || body==Body::Bud; }
    bool coat() const { return body==Body::Coat || body==Body::Jacket; }
};
inline constexpr Outfit roster[]{
    {monsterId(14,2),    Body::Bumble,     Gear::None,    0.6f,    1.259439f,   {119,179,48,255},     -0.79776f},
    {monsterId(16,1),    Body::Coat,       Gear::Sack,    0.65f,   2.0f,        {169,68,32,255},      0.6579f},
    {monsterId(16,2),    Body::Jacket,     Gear::Box,     0.6f,    2.0f,        {207,68,45,255},      1.08682f},
    {monsterId(22,2),    Body::Coat,       Gear::Sack,    0.7f,    2.0f,        {237,231,187,255},    -0.6021f},
    {monsterId(22,3),    Body::Coat,       Gear::Sack,    0.8f,    2.0f,        {130,83,166,255},     0.53187f},
    {monsterId(23,0,1),  Body::Bull,       Gear::None,    0.5f,    1.5f,        {101,58,147,255},     1.80146f},
    {monsterId(24),      Body::Jacket,     Gear::None,    0.6f,    2.0f,        {170,89,50,255},      1.85f},
    {monsterId(24,1),    Body::Coat,       Gear::None,    0.6f,    2.0f,        {67,139,127,255},     0.58032f},
    {monsterId(24,2),    Body::Jacket,     Gear::None,    0.65f,   2.0f,        {64,78,102,255},      3.10282f},
    {monsterId(24,3),    Body::Jacket,     Gear::None,    0.65f,   2.0f,        {214,166,82,255},     0.3696f},
    {monsterId(25,6),    Body::Honey,      Gear::Box,     0.65f,   0.990202f,   {107,175,65,255},     0.01458f},
    {monsterId(29),      Body::BrownHare,  Gear::None,    0.6f,    1.563f,      {179,132,100,255},    0.06237f},
    {monsterId(29,2),    Body::PaleSpider, Gear::Eggs,    0.65f,   1.415718f,   {231,211,179,255},    -0.71643f},
    {monsterId(29,3),    Body::WhiteHare,  Gear::None,    0.8f,    2.084f,      {170,96,92,255},      -0.18748f},
    {monsterId(32),      Body::Beetle,     Gear::None,    0.6f,    1.8754f,     {108,158,97,255},     -0.44815f},
    {monsterId(35),      Body::Coat,       Gear::None,    0.65f,   2.0f,        {86,132,140,255},     0.57901f},
    {monsterId(35,1),    Body::Hawk,       Gear::Chain,   0.5f,    2.736753f,   {82,148,175,255},     -0.24613f},
    {monsterId(35,2),    Body::Coat,       Gear::None,    0.65f,   2.0f,        {189,84,57,255},      0.86958f},
    {monsterId(35,3),    Body::Hawk,       Gear::Chain,   0.5f,    2.736753f,   {191,77,49,255},      0.07273f},
    {monsterId(44),      Body::Drum,       Gear::None,    0.65f,   0.756934f,   {175,116,69,255},     0.84996f},
    {monsterId(44,1),    Body::Drum,       Gear::None,    0.65f,   0.756934f,   {210,56,37,255},      1.0876f},
    {monsterId(58),      Body::Digger,     Gear::None,    0.6f,    1.12f,       {215,147,82,255},     -0.72294f},
    {monsterId(58,1),    Body::Digger,     Gear::None,    0.6f,    1.12f,       {120,136,145,255},    -0.58303f},
    {monsterId(59),      Body::Digger,     Gear::None,    0.65f,   1.12f,       {177,82,87,255},      -0.46818f},
    {monsterId(60,1),    Body::Beacon,     Gear::None,    0.75f,   0.707809f,   {209,78,66,255},      -0.69545f},
    {monsterId(60,2),    Body::Beacon,     Gear::None,    0.75f,   0.707809f,   {255,229,160,255},    -0.75103f},
    {monsterId(77),      Body::WhiteHare,  Gear::None,    0.45f,   1.17f,       {255,223,175,255},    -0.76488f},
    {monsterId(80),      Body::Honey,      Gear::None,    0.5f,    1.143409f,   {237,138,60,255},     -0.05822f},
    {monsterId(86),      Body::BrownHare,  Gear::None,    0.6f,    1.888796f,   {218,136,78,255},     -0.88236f},
    {monsterId(89),      Body::Rat,        Gear::None,    0.6f,    2.797752f,   {191,151,127,255},    -0.19117f},
    {monsterId(205),     Body::Coat,       Gear::Hive,    0.7f,    2.0f,        {219,158,49,255},     -0.05797f},
    {monsterId(223),     Body::Bull,       Gear::None,    0.95f,   2.85f,       {167,103,57,255},     0.88906f},
    {monsterId(810),     Body::Rat,        Gear::None,    0.45f,   2.097976f,   {123,147,155,255},    -0.00813f},
    {monsterId(812),     Body::Beacon,     Gear::None,    0.65f,   0.817177f,   {96,117,139,255},     -0.69359f},
    {monsterId(817),     Body::Coat,       Gear::Sack,    0.7f,    2.0f,        {148,187,173,255},    -0.34707f},
    {monsterId(817,1),   Body::Jacket,     Gear::Sack,    0.7f,    2.0f,        {132,77,152,255},     1.47782f},
    {monsterId(820),     Body::Stack,      Gear::None,    0.52f,   0.842541f,   {173,135,94,255},     1.13974f},
    {monsterId(820,1),   Body::Stack,      Gear::None,    0.52f,   0.842541f,   {103,69,67,255},      2.07981f},
    {monsterId(822),     Body::Jacket,     Gear::Shield,  0.65f,   2.0f,        {163,47,38,255},      -0.05417f},
    {monsterId(823),     Body::Stack,      Gear::None,    0.65f,   0.67323f,    {153,96,60,255},      1.51383f},
    {monsterId(826),     Body::Stack,      Gear::None,    0.52f,   0.770263f,   {165,178,174,255},    1.08194f},
    {monsterId(827),     Body::Coat,       Gear::Mask,    0.6f,    2.0f,        {176,119,81,255},     0.03416f},
    {monsterId(827,1),   Body::Coat,       Gear::Mask,    0.6f,    2.0f,        {154,52,55,255},      0.44268f},
    {monsterId(861),     Body::Bud,        Gear::None,    0.5f,    1.301083f,   {209,114,127,255},    -0.86535f},
    {monsterId(862),     Body::Bud,        Gear::None,    0.6f,    1.084003f,   {134,178,82,255},     -0.8733f},
    {monsterId(874),     Body::Jacket,     Gear::Jug,     0.65f,   2.0f,        {113,160,88,255},     0.50756f},
    {monsterId(889),     Body::Jacket,     Gear::Bones,   0.65f,   2.0f,        {203,186,149,255},    0.15409f},
};

// Bound the search to variants of one type. Avoid a full roster walk for
// each colour, shadow and visibility query, including unmapped identities.
inline constexpr auto first=[] {
    std::array<int,roster[std::size(roster)-1].id.type+1> indices{};
    for(int i=int(std::size(roster))-1;i>=0;--i)indices[roster[i].id.type]=i+1;
    return indices;
}();
inline const Outfit *outfit(MonsterId id) {
    if(id.type<0||id.type>=int(first.size())||!first[id.type])return nullptr;
    for(size_t i=first[id.type]-1;i<std::size(roster)&&roster[i].id.type==id.type;++i)
        if(roster[i].id==id)return &roster[i];
    return nullptr;
}
} // namespace dw::canyonCast
