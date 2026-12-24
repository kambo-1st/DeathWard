#pragma once

namespace dw::canyonRock {
struct Shelf {
    double distance, height;
    unsigned colour;
};
// canyon.js basin(). The lowest vertices start below sand. Intersect
// the final displaced facets with sand, after applying each vertex's h.
inline constexpr Shelf shelves[] = {
    {.18, -.22, 0xcf6035}, {.66, .47, 0xa84026},
    {.77, 1.25, 0xe57940}, {.92, 1.83, 0xffaa58}, {1.24, 2.1, 0xff994c},
    {2.65, 2.32, 0xbb4e2c}, {2.98, 3.56, 0xe3733c}, {3.32, 4, 0xffae5c},
    {3.66, 4.2, 0xfc9544}, {9.5, 4.6, 0xbb5631}, {10.1, 5.9, 0xe2753c},
    {10.9, 6.45, 0xfa994a}, {15.1, 6.8, 0xc45c31}, {16, 8.5, 0xf2a254},
    {16.65, 8.83, 0xe88641}, {32, 9.3, 0}
};
} // namespace dw::canyonRock
