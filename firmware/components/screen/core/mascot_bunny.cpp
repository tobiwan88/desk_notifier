// screen: drawing the bunny (plain white, pink inner ears, the right ear tip folded). Pure C++.
#include "screen/core/mascot_draw.hpp"

namespace screen::mdraw {

// ---- the bunny: plain white, pink inner ears, the right ear tip folded, a smile with two front teeth --------------
//
// The visit pose (MascotLook, all zero = the normal drawing, byte for byte):
//   head_dy  the head (ears, face, hats) moves down (+) or up (-); the body squashes/stretches with it, the feet stay.
//            The ears follow it: lowered head = ears laid back (4 deg per unit, at most 30), raised head = perked up.
//   sway     the head moves sideways by sway, the body by 0.4 * sway; the ears swing 2 deg per unit.
//   chew     -1..1: the teeth move 1.5 up/down, the nose wiggles, the ears twitch (left +5 deg, right -3 deg).
//   cheeks   full cheeks bulge out on both sides of the face.
//   limbs    Rest = paws on the belly; Hold = both paws under the chin (110.5/129.5, 142), Up = both arms raised,
//            Wave = the right arm waves, Pat = the right paw pats the belly. Paws move by (0.4 sway, 0.4 head_dy).

namespace {

constexpr std::uint32_t W = 0xFBFAF7, OL = 0xC9D3CC, PINK = 0xF4B3BE, INK = 0x120F14;

// (x, y) turned by `deg` around (px, py); exact for deg == 0
Pt turn(float x, float y, float px, float py, float deg) {
    if (deg == 0) return {x, y};
    const float a = deg * kDeg, c = std::cos(a), s = std::sin(a);
    const float dx = x - px, dy = y - py;
    return {px + dx * c - dy * s, py + dx * s + dy * c};
}

// one arm raised from the shoulder (sx, sy) to the paw at (px, py)
void arm(const P& p, float sx, float sy, float px, float py) {
    p.line(sx, sy, px, py, 6.2f, OL);
    p.line(sx, sy, px, py, 4.8f, W);
    p.oellipse(px, py, 6.5f, 7.0f, W, OL);
}

}  // namespace

void bunny(const P& p, const MascotLook& l, std::uint32_t t) {
    const float hx = l.sway, hy = l.head_dy;        // the head's offset
    const float bx = l.sway * 0.4f, py = l.head_dy * 0.4f;  // the body's and paws' offset
    p.oellipse(98, 190, 15, 6, W, OL);
    p.oellipse(142, 190, 15, 6, W, OL);
    p.oellipse(120 + bx, 158 + hy * 0.5f, 42 + hy * 0.25f, 33 - hy * 0.5f, W, OL);

    // the ears turn around their roots in the head
    const float fold = std::clamp(hy * 4, -10.0f, 30.0f);
    const float dl = -fold + l.sway * 2 + l.chew * 5, dr = fold + l.sway * 2 - l.chew * 3;
    const float lpx = 108 + hx, lpy = 84 + hy, rpx = 134 + hx, rpy = 85 + hy;
    Pt c = turn(104 + hx, 54 + hy, lpx, lpy, dl);
    p.oellipse(c.x, c.y, 11, 32, W, OL, -8 + dl);
    c = turn(104 + hx, 56 + hy, lpx, lpy, dl);
    p.ellipse(c.x, c.y, 5, 22, PINK, -8 + dl);
    c = turn(138 + hx, 64 + hy, rpx, rpy, dr);
    p.oellipse(c.x, c.y, 11, 22, W, OL, 10 + dr);
    c = turn(138 + hx, 66 + hy, rpx, rpy, dr);
    p.ellipse(c.x, c.y, 5, 14, PINK, 10 + dr);
    c = turn(152 + hx, 44 + hy, rpx, rpy, dr);
    p.oellipse(c.x, c.y, 9, 15, W, OL, 62 + dr);

    if (l.cheeks) {  // full cheeks: outlined bulges behind the head, merged into it below
        p.oellipse(91 + hx, 117 + hy, 10, 8.5f, W, OL);
        p.oellipse(149 + hx, 117 + hy, 10, 8.5f, W, OL);
    }
    p.oellipse(120 + hx, 104 + hy, 35, 31, W, OL);
    if (l.cheeks) {
        p.ellipse(91 + hx, 117 + hy, 10, 8.5f, W);
        p.ellipse(149 + hx, 117 + hy, 10, 8.5f, W);
    }
    if (l.wear.scarf) scarf(p, 92 + bx, 148 + bx, 134 + py, 132 + bx);
    switch (l.limbs) {
        case Limbs::Rest:
            p.oellipse(110 + bx, 166 + py, 7, 9, W, OL);
            p.oellipse(130 + bx, 166 + py, 7, 9, W, OL);
            break;
        case Limbs::Hold:
            p.oellipse(110.5f + bx, 142 + py, 6.5f, 7.5f, W, OL, -18);
            p.oellipse(129.5f + bx, 142 + py, 6.5f, 7.5f, W, OL, 18);
            break;
        case Limbs::Up:
            arm(p, 98 + bx, 150 + py, 84 + bx, 122 + py);
            arm(p, 142 + bx, 150 + py, 156 + bx, 122 + py);
            break;
        case Limbs::Wave: {
            const float w = wave(t, 700);
            p.oellipse(110 + bx, 166 + py, 7, 9, W, OL);
            arm(p, 148 + bx, 144 + py, 160 + bx + 4 * w, 125 + py + std::fabs(w) * 2);
            break;
        }
        case Limbs::Pat: {
            const float tap = std::fabs(wave(t, 900));
            p.oellipse(108 + bx, 166 + py, 7, 9, W, OL);
            p.oellipse(134 + bx, 154 + py - tap * 6, 7, 8, W, OL, 25);
            break;
        }
    }
    const bool bl = blink_now(l, t);
    eye(p, 103 + hx, 100 + hy, 5.5f, l.face, INK, bl);
    eye(p, 137 + hx, 100 + hy, 5.5f, l.face, INK, bl);
    if (l.face == Face::Worried) brows(p, 103 + hx, 137 + hx, 90 + hy, 5, INK);
    const float nd = l.chew * 0.6f, td = l.chew * 1.5f;  // the nose wiggles, the teeth go up and down
    const Pt nose[3] = {{116 + hx, 111 + hy + nd}, {124 + hx, 111 + hy + nd}, {120 + hx, 116 + hy + nd}};
    p.poly(nose, 3, 0xF08A9C);
    constexpr std::uint32_t M = 0x8A8590;
    const float mx = 120 + hx, my = hy + nd;
    switch (l.face) {
        case Face::Open: case Face::Happy:
            p.line(mx, 116 + my, mx, 119 + my, 0.9f, M);
            p.line(mx, 119 + my, mx - 4.5f, 122.5f + my, 0.9f, M); p.line(mx - 4.5f, 122.5f + my, mx - 9.5f, 120.5f + my, 0.9f, M);
            p.line(mx, 119 + my, mx + 4.5f, 122.5f + my, 0.9f, M); p.line(mx + 4.5f, 122.5f + my, mx + 9.5f, 120.5f + my, 0.9f, M);
            p.box(mx - 3.8f, 120.2f + hy + td, mx + 3.8f, 127.4f + hy + td, OL);
            p.box(mx - 3, 121 + hy + td, mx + 3, 126.6f + hy + td, 0xFFFFFF);
            p.line(mx, 121 + hy + td, mx, 126.5f + hy + td, 0.5f, OL);
            break;
        case Face::Half: p.line(mx - 6, 121 + hy, mx + 6, 121 + hy, 0.9f, M); break;
        case Face::Worried: p.ellipse(mx, 122 + hy, 3, 3.5f, 0x7A2430); break;
        case Face::Asleep: p.arc(mx, 117 + hy, 4, kPi * 0.25f, kPi * 0.75f, 0.9f, M); break;
    }
    const int blush = l.face == Face::Happy ? 230 : 190;
    p.ellipse(100 + hx, 116 + hy, 9, 5, 0xF4A3B2, 0, blush);
    p.ellipse(140 + hx, 116 + hy, 9, 5, 0xF4A3B2, 0, blush);
    if (l.wear.hat) knitted_hat(p, 120 + hx, 80 + hy, 30, 18);
    if (l.wear.summer) {  // a straw hat, the ears poke out above the brim
        p.ellipse(120 + hx, 80 + hy, 42, 8, 0xE8C27A);
        p.dome(120 + hx, 79 + hy, 24, 14, 0xEDCB86);
        p.line(97 + hx, 78 + hy, 143 + hx, 78 + hy, 2.6f, kHatRed);
    }
}

Anchors bunny_anchors() noexcept {
    // hat: on the crown between the ear roots (a brim wider than ~40 covers the roots, the ears stay above it);
    // hold: between the paws of Limbs::Hold, under the chin; mouth: the teeth; belly; feet: the soles
    return {{121, 76}, 40, {120, 139}, {120, 124}, {120, 160}, 196, {110, 166}, {130, 166}};
}

}  // namespace screen::mdraw
