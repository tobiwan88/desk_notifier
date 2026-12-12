// screen: drawing the bunny (plain white, pink inner ears, the right ear tip folded). Pure C++.
#include "screen/core/mascot_draw.hpp"

namespace screen::mdraw {

// ---- the bunny: plain white, pink inner ears, the right ear tip folded, a smile with two front teeth --------------

void bunny(const P& p, const MascotLook& l, std::uint32_t t) {
    constexpr std::uint32_t W = 0xFBFAF7, OL = 0xC9D3CC, PINK = 0xF4B3BE, INK = 0x120F14;
    p.oellipse(98, 190, 15, 6, W, OL);
    p.oellipse(142, 190, 15, 6, W, OL);
    p.oellipse(120, 158, 42, 33, W, OL);
    p.oellipse(104, 54, 11, 32, W, OL, -8);
    p.ellipse(104, 56, 5, 22, PINK, -8);
    p.oellipse(138, 64, 11, 22, W, OL, 10);
    p.ellipse(138, 66, 5, 14, PINK, 10);
    p.oellipse(152, 44, 9, 15, W, OL, 62);
    p.oellipse(120, 104, 35, 31, W, OL);
    if (l.wear.scarf) scarf(p, 92, 148, 134, 132);
    p.oellipse(110, 166, 7, 9, W, OL);
    p.oellipse(130, 166, 7, 9, W, OL);
    const bool bl = blink_now(l, t);
    eye(p, 103, 100, 5.5f, l.face, INK, bl);
    eye(p, 137, 100, 5.5f, l.face, INK, bl);
    if (l.face == Face::Worried) brows(p, 103, 137, 90, 5, INK);
    const Pt nose[3] = {{116, 111}, {124, 111}, {120, 116}};
    p.poly(nose, 3, 0xF08A9C);
    constexpr std::uint32_t M = 0x8A8590;
    switch (l.face) {
        case Face::Open: case Face::Happy:
            p.line(120, 116, 120, 119, 0.9f, M);
            p.line(120, 119, 115.5f, 122.5f, 0.9f, M); p.line(115.5f, 122.5f, 110.5f, 120.5f, 0.9f, M);
            p.line(120, 119, 124.5f, 122.5f, 0.9f, M); p.line(124.5f, 122.5f, 129.5f, 120.5f, 0.9f, M);
            p.box(116.2f, 120.2f, 123.8f, 127.4f, OL);
            p.box(117, 121, 123, 126.6f, 0xFFFFFF);
            p.line(120, 121, 120, 126.5f, 0.5f, OL);
            break;
        case Face::Half: p.line(114, 121, 126, 121, 0.9f, M); break;
        case Face::Worried: p.ellipse(120, 122, 3, 3.5f, 0x7A2430); break;
        case Face::Asleep: p.arc(120, 117, 4, kPi * 0.25f, kPi * 0.75f, 0.9f, M); break;
    }
    const int blush = l.face == Face::Happy ? 230 : 190;
    p.ellipse(100, 116, 9, 5, 0xF4A3B2, 0, blush);
    p.ellipse(140, 116, 9, 5, 0xF4A3B2, 0, blush);
    if (l.wear.hat) knitted_hat(p, 120, 80, 30, 18);
    if (l.wear.summer) {  // a straw hat, the ears poke out above the brim
        p.ellipse(120, 80, 42, 8, 0xE8C27A);
        p.dome(120, 79, 24, 14, 0xEDCB86);
        p.line(97, 78, 143, 78, 2.6f, kHatRed);
    }
}

Anchors bunny_anchors() noexcept {
    // placeholder values (the bunny chunk refines them): hat between the ears, paws in front of the belly
    return {{121, 76}, 44, {120, 146}, {120, 122}, {120, 158}, 196, {110, 166}, {130, 166}};
}

}  // namespace screen::mdraw
