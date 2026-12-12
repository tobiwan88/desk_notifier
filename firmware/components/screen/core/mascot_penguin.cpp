// screen: drawing the penguin (dark blue back, white front, orange beak and feet). Pure C++.
//
// The visit pose (MascotLook, see visit_view.hpp), in design units:
//   limbs   Rest = flippers hanging; Hold = both turned inward in front of the belly (tips meet at the hold anchor);
//           Up = both raised, fluttering; Wave = the right flipper up, waving; Pat = the right flipper patting the belly
//   head_dy the face (eyes, beak, glasses, hat) moves down (+) or up (-); looking up also tips the beak up
//   sway    the body leans about the feet (+ right, about `sway` units at eye height), the other foot lifts: a waddle
//   chew    |chew| opens the beak (0 closed, 1 wide open)
//   cheeks  full: a round belly
// All zero (Limbs::Rest) is exactly the normal drawing.
#include "screen/core/mascot_draw.hpp"

namespace screen::mdraw {

namespace {

constexpr std::uint32_t BACK = 0x2B3145, FRONT = 0xF5F7FA, ORANGE = 0xF29E38, INK = 0x1C2030;
constexpr float kFeetY = 190;  // the lean turns about the middle of the feet

// The lean: design point (x, y) of the upright penguin to where it is drawn. Exact when upright.
struct Lean {
    float c = 1, s = 0;
    bool on = false;
    explicit Lean(float sway) {
        if (sway == 0) return;
        on = true;
        s = std::clamp(sway / (kFeetY - 106), -0.4f, 0.4f);  // eye height moves by `sway`
        c = std::sqrt(1 - s * s);
    }
    Pt operator()(float x, float y) const {
        if (!on) return {x, y};
        const float dx = x - 120, dy = y - kFeetY;
        return {120 + dx * c - dy * s, kFeetY + dx * s + dy * c};
    }
    float deg() const { return on ? std::asin(s) / kDeg : 0.0f; }
};

// One flipper. side -1 left, +1 right; `out` = degrees swung out from hanging straight down (negative = inward,
// across the belly). The rest pose (18 degrees) is the original drawing.
void flipper(const P& p, const Lean& L, float side, float out) {
    const float a = out * kDeg;
    const Pt piv = L(120 + side * 39.2f, 121.1f);
    const float len = 22;
    p.ellipse(piv.x + side * std::sin(a) * len, piv.y + std::cos(a) * len, 10, 26, BACK, -side * out + L.deg());
}

}  // namespace

// Where a point of the penguin is drawn in this pose (design units): `head` points also follow head_dy.
// (Declared again in visit_penguin.cpp, which puts things on the beak, the head and the glasses.)
Pt penguin_point(const MascotLook& l, float x, float y, bool head) noexcept {
    return Lean(l.sway)(x, head ? y + l.head_dy : y);
}

// ---- the penguin: dark blue back, white front, orange beak and feet -------------------------------------------

void penguin(const P& p, const MascotLook& l, std::uint32_t t) {
    const Lean L(l.sway);
    const float hy = l.head_dy;
    auto H = [&](float x, float y) { return L(x, y + hy); };  // a point on the head
    const float deg = L.deg();

    // feet: the one on the far side of the lean lifts
    const float lift = std::min(std::fabs(l.sway), 8.0f) * 0.6f;
    p.ellipse(104, 190 - (l.sway > 0 ? lift : 0.0f), 13, 6, ORANGE);
    p.ellipse(136, 190 - (l.sway < 0 ? lift : 0.0f), 13, 6, ORANGE);

    // flippers behind the body (hanging, raised, waving)
    const float flutter = wave(t, 360) * 14;
    switch (l.limbs) {
        case Limbs::Rest:
        case Limbs::Pat:
            if (L.on) flipper(p, L, -1, 18);
            else p.ellipse(74, 142, 10, 26, BACK, 18);
            if (l.limbs == Limbs::Rest) {
                if (L.on) flipper(p, L, 1, 18);
                else p.ellipse(166, 142, 10, 26, BACK, -18);
            }
            break;
        case Limbs::Up:
            flipper(p, L, -1, 118 + flutter);
            flipper(p, L, 1, 118 - flutter);
            break;
        case Limbs::Wave:
            flipper(p, L, -1, 18);
            flipper(p, L, 1, 140 + wave(t, 520) * 22);
            break;
        case Limbs::Hold: break;
    }

    // body, belly, face patches
    const Pt body = L(120, 132), belly = L(120, 146);
    p.ellipse(body.x, body.y, 48, 58, BACK, deg);
    if (l.cheeks) {  // too full: a round belly, a little shine
        const Pt b = L(120, 151);
        p.ellipse(b.x, b.y, 41, 40, 0xC9CFDA, deg);
        p.ellipse(b.x, b.y, 39.5f, 38.5f, FRONT, deg);
        const Pt sh = L(104, 140);
        p.ellipse(sh.x, sh.y, 7, 4, 0xFFFFFF, deg - 30);
    } else {
        p.ellipse(belly.x, belly.y, 34, 40, FRONT, deg);
    }
    if (hy < 0) {  // looking up: the head rises out of the body a little
        const Pt top = H(120, 92);
        p.ellipse(top.x, top.y, 36, 22, BACK, deg);
    }
    const Pt pl = H(108, 110), pr = H(132, 110);
    p.ellipse(pl.x, pl.y, 14, 15, FRONT);
    p.ellipse(pr.x, pr.y, 14, 15, FRONT);
    if (l.wear.scarf) {
        const Pt s0 = L(90, 137), s1 = L(150, 137), st = L(138, 137);
        scarf(p, s0.x, s1.x, s0.y, st.x);
    }

    // flippers in front: holding something, or patting the belly
    if (l.limbs == Limbs::Hold) {
        flipper(p, L, -1, -52);
        flipper(p, L, 1, -52);
    } else if (l.limbs == Limbs::Pat) {
        flipper(p, L, 1, -38 + wave(t, 700) * 12);
    }

    // the face
    const bool bl = blink_now(l, t);
    const Pt el = H(108, 106), er = H(132, 106);
    eye(p, el.x, el.y, 4.5f, l.face, INK, bl);
    eye(p, er.x, er.y, 4.5f, l.face, INK, bl);
    if (l.face == Face::Worried) brows(p, el.x, er.x, H(0, 97).y, 4.5f, INK);
    const float gape = std::min(std::fabs(l.chew), 1.0f);
    const float up = hy < 0 ? std::min(-hy, 10.0f) * 0.35f : 0.0f;  // the beak tips up when it looks up
    if (gape > 0) {  // open: dark inside, the upper half lifts, the lower half drops
        const Pt m = H(120, 120 - up * 0.5f);
        p.ellipse(m.x, m.y, 6, 1.5f + 4 * gape, 0x7A2A2A, deg);
        const Pt up3[3] = {H(112.5f, 116 - 2 * gape), H(127.5f, 116 - 2 * gape), H(120, 121 - up - 3 * gape)};
        p.poly(up3, 3, ORANGE);
        const Pt lo3[3] = {H(114.5f, 120 + 1.5f * gape), H(125.5f, 120 + 1.5f * gape), H(120, 124 - up + 3 * gape)};
        p.poly(lo3, 3, 0xD9832C);
    } else if (hy != 0 || L.on) {
        const Pt beak[3] = {H(113, 116), H(127, 116), H(120, 125 - up)};
        p.poly(beak, 3, ORANGE);
    } else {
        const Pt beak[3] = {{113, 116}, {127, 116}, {120, 125}};
        p.poly(beak, 3, ORANGE);
    }
    if (l.face == Face::Worried) {
        const Pt w0 = H(116, 119), w1 = H(124, 119);
        p.line(w0.x, w0.y, w1.x, w1.y, 0.8f, 0xB86A20);
    }
    const Pt cl = H(98, 118), cr = H(142, 118);
    p.ellipse(cl.x, cl.y, 5, 3, 0xF5A3A3, 0, 200);
    p.ellipse(cr.x, cr.y, 5, 3, 0xF5A3A3, 0, 200);
    if (l.glasses) {
        const float gy = l.glasses_up ? 86.0f : 107.0f;
        const Pt gl = H(108, gy), gr = H(132, gy), b0 = H(117.5f, gy), b1 = H(122.5f, gy);
        p.arc(gl.x, gl.y, 9.5f, 0, 2 * kPi, 1.2f, 0x8B5E3C);
        p.arc(gr.x, gr.y, 9.5f, 0, 2 * kPi, 1.2f, 0x8B5E3C);
        p.line(b0.x, b0.y, b1.x, b1.y, 1.2f, 0x8B5E3C);
    }
    if (l.wear.hat) {
        const Pt h = H(120, 95);
        knitted_hat(p, h.x, h.y, 40, 28);
    }
    if (l.wear.summer && l.limbs == Limbs::Rest) {  // an ice lolly in the right flipper (busy during a visit)
        const Pt a = L(170, 152), b = L(173, 168), c = L(169, 138), d = L(167, 133), f = L(166, 142);
        p.line(a.x, a.y, b.x, b.y, 1.6f, 0xE8C27A);
        p.ellipse(c.x, c.y, 7, 12, 0xF27B9B, -8 + deg);
        p.ellipse(d.x, d.y, 3, 4, 0xFFC2D2, -8 + deg);
        p.ellipse(f.x, f.y, 10, 22, BACK, -30 + deg);
    }
}

Anchors penguin_anchors() noexcept {
    // hat brim on the crown, held things where the Hold flippers meet, the beak, the belly, the feet's soles,
    // the flipper tips at rest
    return {{120, 82}, 50, {120, 146}, {120, 120}, {120, 150}, 196, {66, 164}, {174, 164}};
}

}  // namespace screen::mdraw
