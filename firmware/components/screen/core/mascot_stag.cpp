// screen: drawing the stag (warm brown, cream muzzle, antlers). Pure C++.
#include "screen/core/mascot_draw.hpp"

namespace screen::mdraw {

// ---- the stag: warm brown, cream muzzle, antlers --------------------------------------------------------------

void antlers(const P& p) {
    constexpr std::uint32_t A = 0xE8D3A8;
    p.line(106, 76, 98, 46, 3, A); p.line(101, 58, 86, 50, 3, A);
    p.line(134, 76, 142, 46, 3, A); p.line(139, 58, 154, 50, 3, A);
}

void stag(const P& p, const MascotLook& l, std::uint32_t t) {
    constexpr std::uint32_t BODY = 0xB5734A, HEAD = 0xC98557, DARK = 0x9A5F3B, INK = 0x2A1A12;
    if (!l.wear.hat) antlers(p);
    p.ellipse(92, 186, 14, 8, DARK);
    p.ellipse(148, 186, 14, 8, DARK);
    p.ellipse(120, 160, 40, 32, BODY);
    p.ellipse(120, 166, 20, 18, 0xC98F5E);
    p.ellipse(86, 90, 13, 6.5f, HEAD, -25);
    p.ellipse(154, 90, 13, 6.5f, HEAD, 25);
    p.ellipse(88, 90, 7, 3, 0xE8A890, -25);
    p.ellipse(152, 90, 7, 3, 0xE8A890, 25);
    p.circle(120, 102, 31, HEAD);
    if (l.wear.scarf) scarf(p, 94, 146, 131, 132);
    p.ellipse(120, 114, 15, 10, 0xF2DCC2);
    p.ellipse(120, 109, 5, 4, 0xD9584A);
    const bool bl = blink_now(l, t);
    eye(p, 107, 97, 4.5f, l.face, INK, bl);
    eye(p, 133, 97, 4.5f, l.face, INK, bl);
    if (l.face == Face::Worried) brows(p, 107, 133, 88, 4.5f, INK);
    constexpr std::uint32_t M = 0x3A2418;
    switch (l.face) {
        case Face::Open: case Face::Happy: p.arc(120, 116, 5, kPi * 0.2f, kPi * 0.8f, 1.1f, M); break;
        case Face::Half: p.line(115, 120, 125, 120, 0.9f, M); break;
        case Face::Worried: p.ellipse(120, 121, 2.5f, 3, 0x5A2A2A); break;
        case Face::Asleep: p.arc(120, 116, 3.5f, kPi * 0.25f, kPi * 0.75f, 0.9f, M); break;
    }
    p.ellipse(98, 108, 5, 3, 0xF29C8C, 0, 190);
    p.ellipse(142, 108, 5, 3, 0xF29C8C, 0, 190);
    if (l.wear.summer && l.face != Face::Asleep) {  // sunglasses
        p.ellipse(107, 97, 8, 6, 0x1C1C24);
        p.ellipse(133, 97, 8, 6, 0x1C1C24);
        p.line(115, 95, 125, 95, 1.2f, 0x1C1C24);
        p.ellipse(104, 95, 2.5f, 1.5f, 0x8A8AA0);
        p.ellipse(130, 95, 2.5f, 1.5f, 0x8A8AA0);
    }
    if (l.wear.hat) { knitted_hat(p, 120, 80, 26, 15); antlers(p); }
}

Anchors stag_anchors() noexcept {
    // placeholder values (the stag chunk refines them): no arms, `hold` is the ground in front of it
    return {{120, 74}, 42, {120, 190}, {120, 116}, {120, 162}, 194, {92, 186}, {148, 186}};
}

}  // namespace screen::mdraw
