// screen: drawing the stag (warm brown, cream muzzle, antlers). Pure C++.
//
// The visit pose (MascotLook, see visit_stag.cpp) as the stag shows it. It has no arms, so everything happens with
// the head, the ears and the body:
//   head_dy  the head (with ears, antlers and the knitted hat) moves down (+) or up (-): eating, sipping, a header
//   sway     the head moves sideways by `sway`, the body by a third of it; the head tilts its chin towards the lean
//            (kTiltPerSway degrees per unit) around the middle of the head
//   chew     -1..1: the jaw moves, the mouth becomes a small round mouth that opens with chew (1 = a yawn)
//   cheeks   full cheeks
//   lift < 0 lying down: the legs fold under the body (render_mascot_visit moves the whole stag down)
//   limbs    the ears: Up = perked up, Pat = flopped out (relaxed, being scratched), Wave = the right ear flicks;
//            Rest and Hold = the normal ears (it never holds anything)
// All zero (the default look) draws exactly the idle stag.
#include "screen/core/mascot_draw.hpp"

namespace screen::mdraw {

[[nodiscard]] Pt stag_head_pt(const MascotLook& l, Pt q) noexcept;

namespace {

constexpr float kPivX = 120, kPivY = 102;  // the head turns around its middle
constexpr float kTiltPerSway = -1.1f;      // degrees per unit of sway: the chin goes with the lean

// Moves (and turns) design points. Without a turn it only adds the offset, so a zero offset gives exactly the
// same coordinates.
struct Xf {
    float dx = 0, dy = 0, ca = 1, sa = 0, deg = 0;
    bool rot = false;
    Pt m(float x, float y) const {
        if (!rot) return {x + dx, y + dy};
        const float rx = x - kPivX, ry = y - kPivY;
        return {kPivX + dx + rx * ca - ry * sa, kPivY + dy + rx * sa + ry * ca};
    }
};

Xf head_xf(const MascotLook& l) {
    if (l.sway == 0) return {0, l.head_dy, 1, 0, 0, false};
    const float deg = l.sway * kTiltPerSway;
    return {l.sway, l.head_dy, std::cos(deg * kDeg), std::sin(deg * kDeg), deg, true};
}

// A painter that hands the moved points to P.
struct H {
    const P& p;
    Xf x;
    bool rot;
    float deg;
    H(const P& painter, Xf xf) : p(painter), x(xf), rot(xf.rot), deg(xf.deg) {}
    Pt m(float px, float py) const { return x.m(px, py); }
    void circle(float x, float y, float r, std::uint32_t c, int a = 256) const {
        const Pt q = m(x, y);
        p.circle(q.x, q.y, r, c, a);
    }
    void ellipse(float x, float y, float rx, float ry, std::uint32_t c, float d = 0, int a = 256) const {
        const Pt q = m(x, y);
        p.ellipse(q.x, q.y, rx, ry, c, rot ? d + deg : d, a);
    }
    void line(float x0, float y0, float x1, float y1, float r, std::uint32_t c, int a = 256) const {
        const Pt q0 = m(x0, y0), q1 = m(x1, y1);
        p.line(q0.x, q0.y, q1.x, q1.y, r, c, a);
    }
    void arc(float x, float y, float R, float a0, float a1, float w, std::uint32_t c) const {
        const Pt q = m(x, y);
        const float t = rot ? deg * kDeg : 0.0f;
        p.arc(q.x, q.y, R, rot ? a0 + t : a0, rot ? a1 + t : a1, w, c);
    }
    void poly(const Pt* d, int n, std::uint32_t c, int a = 256) const {
        Pt q[16];
        n = std::min(n, 16);
        for (int i = 0; i < n; ++i) q[i] = m(d[i].x, d[i].y);
        p.poly(q, n, c, a);
    }
    void box(float x0, float y0, float x1, float y1, std::uint32_t c, int a = 256) const {
        const Pt q[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
        poly(q, 4, c, a);
    }
    void dome(float x, float y, float rx, float ry, std::uint32_t c) const {
        Pt q[13];
        for (int i = 0; i < 13; ++i) {
            const float a = kPi + kPi * static_cast<float>(i) / 12.0f;
            q[i] = {x + std::cos(a) * rx, y + std::sin(a) * ry};
        }
        poly(q, 13, c);
    }
};

// mascot_draw.hpp's eye, brows, knitted hat and scarf, through H (same shapes, same order)
void eye(const H& p, float x, float y, float r, Face f, std::uint32_t ink, bool blinking) {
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

void brows(const H& p, float lx, float rx, float y, float w, std::uint32_t ink) {
    p.line(lx - w, y, lx + w, y - w * 0.6f, 1.1f, ink);
    p.line(rx + w, y, rx - w, y - w * 0.6f, 1.1f, ink);
}

void knitted_hat(const H& p, float x, float y, float rx, float ry) {
    p.dome(x, y, rx, ry, kHatRed);
    for (int i = -2; i <= 2; ++i) p.line(x + static_cast<float>(i) * rx * 0.33f, y - ry * 0.9f, x + static_cast<float>(i) * rx * 0.36f, y - 2, 0.7f, 0xB8443A);
    p.line(x - rx - 2, y, x + rx + 2, y, 5.5f, kKnitCream);
    p.circle(x, y - ry - 3, 7, kKnitCream);
}

void scarf(const H& p, float x0, float x1, float y, float tail_x) {
    p.line(x0, y, x1, y, 6.5f, kScarfBlue);
    p.box(tail_x - 6, y, tail_x + 6, y + 30, kScarfBlue);
    p.box(tail_x - 6, y + 16, tail_x + 6, y + 19, kKnitCream);
    p.box(tail_x - 6, y + 24, tail_x + 6, y + 27, kKnitCream);
}

void antlers(const H& p) {
    constexpr std::uint32_t A = 0xE8D3A8;
    p.line(106, 76, 98, 46, 3, A); p.line(101, 58, 86, 50, 3, A);
    p.line(134, 76, 142, 46, 3, A); p.line(139, 58, 154, 50, 3, A);
}

// An ear (outer or inner ellipse) turned by `d` degrees around its root (bx, by) on the head.
void ear(const H& h, float x, float y, float rx, float ry, std::uint32_t c, float deg, float bx, float by, float d) {
    if (d == 0) { h.ellipse(x, y, rx, ry, c, deg); return; }
    const float ca = std::cos(d * kDeg), sa = std::sin(d * kDeg), ux = x - bx, uy = y - by;
    h.ellipse(bx + ux * ca - uy * sa, by + ux * sa + uy * ca, rx, ry, c, deg + d);
}

}  // namespace

// Where a point of the head (design units, idle drawing) is in the current pose: for things on the antlers.
Pt stag_head_pt(const MascotLook& l, Pt q) noexcept {
    return head_xf(l).m(q.x, q.y);
}

// ---- the stag: warm brown, cream muzzle, antlers --------------------------------------------------------------

void stag(const P& p, const MascotLook& l, std::uint32_t t) {
    constexpr std::uint32_t BODY = 0xB5734A, HEAD = 0xC98557, DARK = 0x9A5F3B, INK = 0x2A1A12;
    const H h{p, head_xf(l)};
    const H b{p, Xf{l.sway / 3, 0, 1, 0, 0, false}};  // the body leans a little
    const bool lying = l.lift < 0;

    // the ears: perked up, flopped out, or the right one flicking
    float ear_l = 0, ear_r = 0;
    switch (l.limbs) {
        case Limbs::Up: ear_l = 20; ear_r = -20; break;
        case Limbs::Pat: {
            const float flick = std::max(0.0f, wave(t, 900)) * 8;
            ear_l = -16 + flick; ear_r = 16;
            break;
        }
        case Limbs::Wave: ear_r = -28 * std::max(0.0f, wave(t, 520)); break;
        case Limbs::Rest: case Limbs::Hold: break;
    }

    if (!l.wear.hat) antlers(h);
    if (lying) {  // lying in the grass: a long low body, the forelegs folded in front, hooves tucked in
        b.ellipse(120, 166, 46, 29, BODY);
        b.ellipse(120, 171, 22, 15, 0xC98F5E);
        p.ellipse(100, 190, 14, 5.5f, DARK, -6);
        p.ellipse(140, 190, 14, 5.5f, DARK, 6);
        p.ellipse(111, 192, 3.6f, 3, 0x5A3A26);
        p.ellipse(129, 192, 3.6f, 3, 0x5A3A26);
    } else {
        p.ellipse(92, 186, 14, 8, DARK);
        p.ellipse(148, 186, 14, 8, DARK);
        b.ellipse(120, 160, 40, 32, BODY);
        b.ellipse(120, 166, 20, 18, 0xC98F5E);
    }
    ear(h, 86, 90, 13, 6.5f, HEAD, -25, 97, 88, ear_l);
    ear(h, 154, 90, 13, 6.5f, HEAD, 25, 143, 88, ear_r);
    ear(h, 88, 90, 7, 3, 0xE8A890, -25, 97, 88, ear_l);
    ear(h, 152, 90, 7, 3, 0xE8A890, 25, 143, 88, ear_r);
    const bool scarf_first = l.head_dy > 2;  // a lowered head goes over the scarf
    if (l.wear.scarf && scarf_first) scarf(b, 94, 146, 131, 132);
    h.circle(120, 102, 31, HEAD);
    if (l.wear.scarf && !scarf_first) scarf(b, 94, 146, 131, 132);
    if (l.cheeks) {  // full cheeks bulge out at the sides of the muzzle
        h.circle(102, 112, 8.5f, 0xD4925F);
        h.circle(138, 112, 8.5f, 0xD4925F);
    }
    const float jaw = l.chew * 1.3f;
    h.ellipse(120, 114 + jaw, 15, 10, 0xF2DCC2);
    h.ellipse(120, 109, 5, 4, 0xD9584A);
    const bool bl = blink_now(l, t);
    eye(h, 107, 97, 4.5f, l.face, INK, bl);
    eye(h, 133, 97, 4.5f, l.face, INK, bl);
    if (l.face == Face::Worried) brows(h, 107, 133, 88, 4.5f, INK);
    constexpr std::uint32_t M = 0x3A2418;
    if (l.chew != 0) {  // munching: a small round mouth opening and closing
        const float open = (l.chew + 1) * 0.5f;
        h.ellipse(120, 117 + jaw, 2.4f + open * 1.4f, 0.9f + open * 2.4f, 0x5A2A2A);
    } else {
        switch (l.face) {
            case Face::Open: case Face::Happy: h.arc(120, 116, 5, kPi * 0.2f, kPi * 0.8f, 1.1f, M); break;
            case Face::Half: h.line(115, 120, 125, 120, 0.9f, M); break;
            case Face::Worried: h.ellipse(120, 121, 2.5f, 3, 0x5A2A2A); break;
            case Face::Asleep: h.arc(120, 116, 3.5f, kPi * 0.25f, kPi * 0.75f, 0.9f, M); break;
        }
    }
    h.ellipse(98, 108, 5, 3, 0xF29C8C, 0, l.cheeks ? 240 : 190);
    h.ellipse(142, 108, 5, 3, 0xF29C8C, 0, l.cheeks ? 240 : 190);
    if (l.wear.summer && l.face != Face::Asleep) {  // sunglasses
        h.ellipse(107, 97, 8, 6, 0x1C1C24);
        h.ellipse(133, 97, 8, 6, 0x1C1C24);
        h.line(115, 95, 125, 95, 1.2f, 0x1C1C24);
        h.ellipse(104, 95, 2.5f, 1.5f, 0x8A8AA0);
        h.ellipse(130, 95, 2.5f, 1.5f, 0x8A8AA0);
    }
    if (l.wear.hat) { knitted_hat(h, 120, 80, 26, 15); antlers(h); }
}

Anchors stag_anchors() noexcept {
    // no arms: `hold` is the ground in front of it, the "hands" are the front hooves; the hat sits between the
    // antler roots (they are 28 apart at y 74)
    return {{120, 73}, 28, {120, 196}, {120, 117}, {120, 166}, 194, {92, 186}, {148, 186}};
}

}  // namespace screen::mdraw
