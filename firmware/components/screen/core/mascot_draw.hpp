// screen: shared drawing helpers of the new mascots (bunny, stag, lucky cat, penguin), used by mascot_view.cpp,
// mascot_<animal>.cpp and visit_<animal>.cpp. Internal to screen/core; pages include mascot_view.hpp. Pure C++.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "screen/core/draw.hpp"
#include "screen/core/mascot_view.hpp"

namespace screen::mdraw {

using draw::hex;
using draw::Pt;

inline constexpr float kPi = 3.14159265f;
inline constexpr float kDeg = kPi / 180.0f;
inline float ph(std::uint32_t t, std::uint32_t period) noexcept { return static_cast<float>(t % period) / static_cast<float>(period); }
inline float wave(std::uint32_t t, std::uint32_t period) noexcept { return std::sin(2 * kPi * ph(t, period)); }

// Design coordinates (the 240-unit drawings, (120, 120) at (cx, cy)) to the screen.
struct P {
    const Canvas& cv;
    float cx, cy, s;
    float X(float x) const { return cx + (x - 120.0f) * s; }
    float Y(float y) const { return cy + (y - 120.0f) * s; }
    void circle(float x, float y, float r, std::uint32_t c, int a = 256) const { draw::circle(cv, X(x), Y(y), r * s, hex(c), a); }
    void ellipse(float x, float y, float rx, float ry, std::uint32_t c, float deg = 0, int a = 256) const {
        draw::ellipse(cv, X(x), Y(y), rx * s, ry * s, hex(c), deg * kDeg, a);
    }
    // an ellipse with a thin outline (white animals on a light background)
    void oellipse(float x, float y, float rx, float ry, std::uint32_t fill, std::uint32_t line, float deg = 0) const {
        if (line != fill) ellipse(x, y, rx + 1.4f, ry + 1.4f, line, deg);
        ellipse(x, y, rx, ry, fill, deg);
    }
    void ocircle(float x, float y, float r, std::uint32_t fill, std::uint32_t line) const {
        if (line != fill) circle(x, y, r + 1.4f, line);
        circle(x, y, r, fill);
    }
    void line(float x0, float y0, float x1, float y1, float r, std::uint32_t c, int a = 256) const {
        draw::capsule(cv, X(x0), Y(y0), X(x1), Y(y1), std::max(r * s, 0.45f), hex(c), a);
    }
    void arc(float x, float y, float R, float a0, float a1, float w, std::uint32_t c) const {
        draw::arc(cv, X(x), Y(y), R * s, a0, a1, std::max(w * s, 0.5f), hex(c));
    }
    void poly(const Pt* d, int n, std::uint32_t c, int a = 256) const {
        Pt q[16];
        n = std::min(n, 16);
        for (int i = 0; i < n; ++i) q[i] = {X(d[i].x), Y(d[i].y)};
        draw::polygon(cv, q, n, hex(c), a);
    }
    void box(float x0, float y0, float x1, float y1, std::uint32_t c, int a = 256) const {
        const Pt q[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
        poly(q, 4, c, a);
    }
    // the upper half of an ellipse (a knitted hat, a hat crown)
    void dome(float x, float y, float rx, float ry, std::uint32_t c) const {
        Pt q[13];
        for (int i = 0; i < 13; ++i) {
            const float a = kPi + kPi * static_cast<float>(i) / 12.0f;
            q[i] = {x + std::cos(a) * rx, y + std::sin(a) * ry};
        }
        poly(q, 13, c);
    }
};

inline constexpr std::uint32_t kHatRed = 0xD9584A, kKnitCream = 0xF3EDE4, kScarfBlue = 0x3E7CB1;

inline void eye(const P& p, float x, float y, float r, Face f, std::uint32_t ink, bool blinking) {
    switch (f) {
        case Face::Open:
            if (blinking) { p.line(x - r, y, x + r, y, 1.2f, ink); break; }
            p.circle(x, y, r, ink);
            p.circle(x + r * 0.35f, y - r * 0.38f, r * 0.38f, 0xFFFFFF);
            break;
        case Face::Worried:
            p.circle(x, y + r * 0.1f, r * 0.85f, ink);
            p.circle(x + r * 0.3f, y - r * 0.25f, r * 0.3f, 0xFFFFFF);
            break;
        case Face::Happy: p.arc(x, y + r * 0.7f, r * 1.15f, kPi * 1.18f, kPi * 1.82f, 1.4f, ink); break;
        case Face::Half:
            p.ellipse(x, y + r * 0.35f, r, r * 0.5f, ink);
            p.line(x - r * 1.1f, y - r * 0.15f, x + r * 1.1f, y - r * 0.15f, 1.0f, ink);
            break;
        case Face::Asleep: p.arc(x, y - r * 0.6f, r * 1.1f, kPi * 0.18f, kPi * 0.82f, 1.4f, ink); break;
    }
}

// worried brows, sloping up towards the middle
inline void brows(const P& p, float lx, float rx, float y, float w, std::uint32_t ink) {
    p.line(lx - w, y, lx + w, y - w * 0.6f, 1.1f, ink);
    p.line(rx + w, y, rx - w, y - w * 0.6f, 1.1f, ink);
}

inline bool blink_now(const MascotLook& l, std::uint32_t t) {
    return l.blink && l.face == Face::Open && ph(t + static_cast<std::uint32_t>(l.who) * 911u, 3700) > 0.955f;
}

inline void knitted_hat(const P& p, float x, float y, float rx, float ry) {
    p.dome(x, y, rx, ry, kHatRed);
    for (int i = -2; i <= 2; ++i) p.line(x + static_cast<float>(i) * rx * 0.33f, y - ry * 0.9f, x + static_cast<float>(i) * rx * 0.36f, y - 2, 0.7f, 0xB8443A);
    p.line(x - rx - 2, y, x + rx + 2, y, 5.5f, kKnitCream);
    p.circle(x, y - ry - 3, 7, kKnitCream);
}

inline void scarf(const P& p, float x0, float x1, float y, float tail_x) {
    p.line(x0, y, x1, y, 6.5f, kScarfBlue);
    p.box(tail_x - 6, y, tail_x + 6, y + 30, kScarfBlue);
    p.box(tail_x - 6, y + 16, tail_x + 6, y + 19, kKnitCream);
    p.box(tail_x - 6, y + 24, tail_x + 6, y + 27, kKnitCream);
}

// One drawing per animal (mascot_<animal>.cpp). `l` carries the pose (MascotLook::limbs, head_dy, ...).
void bunny(const P& p, const MascotLook& l, std::uint32_t t);
void stag(const P& p, const MascotLook& l, std::uint32_t t);
void cat(const P& p, const MascotLook& l, std::uint32_t t);
void penguin(const P& p, const MascotLook& l, std::uint32_t t);

// Where things go on each animal, design units (mascot_<animal>.cpp). mascot_anchors() dispatches to these.
[[nodiscard]] Anchors bunny_anchors() noexcept;
[[nodiscard]] Anchors stag_anchors() noexcept;
[[nodiscard]] Anchors cat_anchors() noexcept;
[[nodiscard]] Anchors penguin_anchors() noexcept;

}  // namespace screen::mdraw
