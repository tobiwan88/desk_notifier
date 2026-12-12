// screen: drawing the penguin (dark blue back, white front, orange beak and feet). Pure C++.
#include "screen/core/mascot_draw.hpp"

namespace screen::mdraw {

// ---- the penguin: dark blue back, white front, orange beak and feet -------------------------------------------

void penguin(const P& p, const MascotLook& l, std::uint32_t t) {
    constexpr std::uint32_t BACK = 0x2B3145, FRONT = 0xF5F7FA, ORANGE = 0xF29E38, INK = 0x1C2030;
    p.ellipse(104, 190, 13, 6, ORANGE);
    p.ellipse(136, 190, 13, 6, ORANGE);
    p.ellipse(74, 142, 10, 26, BACK, 18);
    p.ellipse(166, 142, 10, 26, BACK, -18);
    p.ellipse(120, 132, 48, 58, BACK);
    p.ellipse(120, 146, 34, 40, FRONT);
    p.ellipse(108, 110, 14, 15, FRONT);
    p.ellipse(132, 110, 14, 15, FRONT);
    if (l.wear.scarf) scarf(p, 90, 150, 137, 138);
    const bool bl = blink_now(l, t);
    eye(p, 108, 106, 4.5f, l.face, INK, bl);
    eye(p, 132, 106, 4.5f, l.face, INK, bl);
    if (l.face == Face::Worried) brows(p, 108, 132, 97, 4.5f, INK);
    const Pt beak[3] = {{113, 116}, {127, 116}, {120, 125}};
    p.poly(beak, 3, ORANGE);
    if (l.face == Face::Worried) p.line(116, 119, 124, 119, 0.8f, 0xB86A20);
    p.ellipse(98, 118, 5, 3, 0xF5A3A3, 0, 200);
    p.ellipse(142, 118, 5, 3, 0xF5A3A3, 0, 200);
    if (l.glasses) {
        const float gy = l.glasses_up ? 86.0f : 107.0f;
        p.arc(108, gy, 9.5f, 0, 2 * kPi, 1.2f, 0x8B5E3C);
        p.arc(132, gy, 9.5f, 0, 2 * kPi, 1.2f, 0x8B5E3C);
        p.line(117.5f, gy, 122.5f, gy, 1.2f, 0x8B5E3C);
    }
    if (l.wear.hat) knitted_hat(p, 120, 95, 40, 28);
    if (l.wear.summer) {  // an ice lolly in the right flipper
        p.line(170, 152, 173, 168, 1.6f, 0xE8C27A);
        p.ellipse(169, 138, 7, 12, 0xF27B9B, -8);
        p.ellipse(167, 133, 3, 4, 0xFFC2D2, -8);
        p.ellipse(166, 142, 10, 22, BACK, -30);
    }
}

Anchors penguin_anchors() noexcept {
    // placeholder values (the penguin chunk refines them): hands = the flippers
    return {{120, 80}, 50, {120, 150}, {120, 121}, {120, 150}, 196, {74, 142}, {166, 142}};
}

}  // namespace screen::mdraw
