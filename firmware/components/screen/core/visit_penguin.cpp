// screen: the penguin's visit, see visit_view.hpp. Pure C++.
//
// The penguin has flippers, not paws: it catches its fish with the beak (head up, beak open), gulps it down (a
// bulge running down the throat) and flaps; holds a mug or a gift between both flippers; waddles at a party; bats
// a snowball back with the right flipper; waters flowers with its own can; pushes its reading glasses up to sleep.
#include <algorithm>
#include <cmath>

#include "screen/core/draw.hpp"
#include "screen/core/mascot_draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/props.hpp"
#include "screen/core/visit_view.hpp"

namespace screen {

namespace mdraw {
// mascot_penguin.cpp: where a design point of the penguin is drawn in this pose (`head` points follow head_dy).
Pt penguin_point(const MascotLook& l, float x, float y, bool head) noexcept;
}  // namespace mdraw

namespace {

using draw::hex;
using draw::Pt;
using mdraw::kPi;

constexpr std::uint32_t kInk = 0x1C2030, kWhite = 0xFFFFFF;
constexpr float kTreatS = 1.35f;

float clamp01(float v) noexcept { return std::clamp(v, 0.0f, 1.0f); }
float smooth(float k) noexcept { k = clamp01(k); return k * k * (3 - 2 * k); }
float pulse(float k, float a, float b, float e) noexcept { return std::min(smooth((k - a) / e), smooth((b - k) / e)); }
float lerp(float a, float b, float k) noexcept { return a + (b - a) * k; }

// Things from the owner come in from the top left, on an arc `arc` px high.
constexpr float kInX = 34, kInY = 56;
Pt fly(float e, Pt to, float arc) noexcept {
    e = clamp01(e);
    return {lerp(kInX, to.x, e), lerp(kInY, to.y, e) - std::sin(kPi * e) * arc};
}

// A design point of the penguin on screen, in its current pose.
Pt at(const VisitCtx& c, const MascotLook& l, float x, float y, bool head = false) noexcept {
    const Pt d = mdraw::penguin_point(l, x, y, head);
    return {c.X(d.x), c.Y(d.y)};
}

// Small outlined shapes in px around (x, y), scaled by s and turned by angle (the Icon style of props_friend.cpp).
struct Ico {
    const Canvas& cv;
    float x, y, s, ca, sa;
    Ico(const Canvas& c, float px, float py, float sc, float ang) noexcept
        : cv(c), x(px), y(py), s(sc), ca(std::cos(ang)), sa(std::sin(ang)) {}
    Pt P(float u, float v) const noexcept { return {x + (u * ca - v * sa) * s, y + (u * sa + v * ca) * s}; }
    void ell(float u, float v, float rx, float ry, float ang, std::uint32_t fill, std::uint32_t line) const noexcept {
        const Pt p = P(u, v);
        const float a = ang + std::atan2(sa, ca);
        if (line != fill) draw::ellipse(cv, p.x, p.y, (rx + 0.7f) * s, (ry + 0.7f) * s, hex(line), a);
        draw::ellipse(cv, p.x, p.y, rx * s, ry * s, hex(fill), a);
    }
    void dot(float u, float v, float r, std::uint32_t c, int alpha = 256) const noexcept {
        const Pt p = P(u, v);
        draw::circle(cv, p.x, p.y, r * s, hex(c), alpha);
    }
    void tri(Pt a, Pt b, Pt c, std::uint32_t col) const noexcept {
        const Pt q[3] = {P(a.x, a.y), P(b.x, b.y), P(c.x, c.y)};
        draw::polygon(cv, q, 3, hex(col));
    }
};

// The penguin's treats (index as stored: 0 herring, 1 shrimp, 2 biscuit), ~22 px long at s = 1, nose to +x.
void treat(const Canvas& cv, float x, float y, float s, int i, float ang) noexcept {
    const Ico g{cv, x, y, s, ang};
    switch (i) {
        case 1: {  // shrimp: a pink curl, a tail fan, feelers
            g.tri({-8, 3}, {-13, -1}, {-13, 7}, 0xD9684E);
            g.ell(-4, 1.5f, 5, 3.6f, -0.5f, 0xF7A08A, 0xC85A42);
            g.ell(2, -0.5f, 5, 4.2f, 0.1f, 0xF7A08A, 0xC85A42);
            g.ell(6.5f, 1.5f, 3.4f, 3.4f, 0, 0xFBB9A6, 0xC85A42);
            g.dot(7.5f, 0.2f, 0.9f, kInk);
            const Pt a = g.P(9, 0), b = g.P(14, -5);
            draw::capsule(cv, a.x, a.y, b.x, b.y, 0.45f * s, hex(0xC85A42));
            break;
        }
        case 2: {  // biscuit: a round butter cookie with a crinkled rim and sugar dots
            g.ell(0, 0, 7, 7, 0, 0xE8BE72, 0xA87A34);
            g.ell(0, 0, 4.6f, 4.6f, 0, 0xF2D08E, 0xF2D08E);
            for (int k = 0; k < 4; ++k) g.dot(k < 2 ? -2.0f + 4.0f * k : -1.5f + 3.0f * (k - 2), k < 2 ? -1.6f : 1.8f, 0.7f, 0xB98A44);
            break;
        }
        default: {  // herring: silver-blue, a dark back, a forked tail, an eye
            g.tri({-9, 0}, {-15, -5}, {-15, 5}, 0x4E6680);
            g.ell(0, 0, 10, 4.2f, 0, 0xB7C8DA, 0x4E6680);
            g.ell(0.5f, -1.8f, 8.5f, 1.6f, 0, 0x6E89A6, 0x6E89A6);
            g.dot(6.5f, -0.8f, 1.1f, kInk);
            g.dot(-2, 1.2f, 1.2f, kWhite, 150);
            break;
        }
    }
}

// The flower bed it waters (left of it, on the hill): three flowers growing with `grow` 0..1.
void flower_bed(const Canvas& cv, float grow, std::uint32_t t) noexcept {
    static constexpr float kX[3] = {42, 58, 74};
    static constexpr std::uint32_t kPetal[3] = {0xF27B9B, 0xB98AE0, 0xF2C14E};
    draw::ellipse(cv, 58, 166, 25, 5, hex(0x7A5A3E));  // the soil
    for (int i = 0; i < 3; ++i) {
        const float g = smooth(grow * 1.4f - static_cast<float>(i) * 0.2f);
        const float x = kX[i] + mdraw::wave(t + static_cast<std::uint32_t>(i) * 500u, 2600) * g, base = 165;
        const float top = base - 3 - 19 * g;
        draw::capsule(cv, kX[i], base, x, top, 1.1f, hex(0x4F8F4A));
        draw::ellipse(cv, kX[i] + 3, base - 4 - 4 * g, 2.6f * g + 0.8f, 1.2f, hex(0x6DB85A), -0.5f);
        if (g > 0.5f) {
            draw::circle(cv, x, top - 1, 1.5f + 4.5f * smooth((g - 0.5f) * 2), hex(kPetal[i]));
            draw::circle(cv, x, top - 1, 2.0f, hex(0xFFE27A));
        }
    }
}

// Two little tap marks next to a foot (happy feet)
void taps(const Canvas& cv, float x, float y, float side, int alpha) noexcept {
    for (int i = 0; i < 2; ++i) {
        const float d = 5 + 4 * static_cast<float>(i);
        draw::capsule(cv, x + side * d, y - 3 - 2 * static_cast<float>(i), x + side * (d + 3), y - 6 - 3 * static_cast<float>(i), 0.8f,
                      hex(0xFFF2B8), alpha);
    }
}

void zzz(const Canvas& cv, float x, float y, std::uint32_t t) noexcept {
    for (int i = 0; i < 3; ++i) {
        const float z = mdraw::ph(t + static_cast<std::uint32_t>(i) * 1000u, 3000);
        if (z > 0.85f) continue;
        const int sz = 1 + (z > 0.3f) + (z > 0.6f);
        draw_text(cv, static_cast<int>(x + z * 14), static_cast<int>(y - z * 30), sz, hex(0xE8E8FF), "Z");
    }
}

// ---- the actions -----------------------------------------------------------------------------------------------
// Each is called twice per frame: front = false sets the pose (and draws what is behind), front = true draws the
// props. The timing is a pure function of the beat, so both calls agree.

void feed(const VisitCtx& c, MascotLook& l, bool front, const Reaction& r) {
    const Beat b = c.b;
    const std::uint32_t t = c.t;
    constexpr float kCatch = 0.8f;  // of Receive
    if (r.too_full) {  // a round belly: it shakes its head, the treat lands on the grass, it pats its belly
        if (!front) {
            l.cheeks = true;
            if (b.phase == Phase::Notice) l.head_dy = -3 * smooth(b.e);
            if (b.phase == Phase::Receive) {
                l.sway = b.e > 0.35f ? 2.5f * std::sin((b.e - 0.35f) * 4 * kPi) : 0.0f;
                l.limbs = b.e > 0.55f ? Limbs::Pat : Limbs::Rest;
            }
            if (b.phase == Phase::Enjoy) { l.limbs = Limbs::Pat; l.face = Face::Half; l.sway = std::sin(b.e * 6 * kPi); }
            if (b.phase == Phase::Thanks) l.limbs = Limbs::Pat;
            return;
        }
        if (b.phase == Phase::Notice) return;
        const Pt ground{60, 166 + l.lift * c.s};
        const float e = b.phase == Phase::Receive ? b.e / kCatch : 1.0f;
        const Pt p = fly(e, ground, 30);
        const float bounce = b.phase == Phase::Receive && e >= 1 ? std::sin((b.e - kCatch) / (1 - kCatch) * kPi) * 4 : 0.0f;
        treat(c.cv, p.x, p.y - bounce, kTreatS, r.item, e < 1 ? e * 9 : 0.15f);
        return;
    }
    if (!front) {
        switch (b.phase) {
            case Phase::Notice: l.head_dy = -3 * smooth(b.e); l.sway = -1.5f * smooth(b.e); break;
            case Phase::Receive:
                l.head_dy = -3 - 3 * smooth(b.e * 2);
                l.sway = -1.5f * (1 - b.e);
                l.chew = b.e < kCatch ? smooth((b.e - 0.3f) / 0.3f) : 0.3f;
                l.limbs = b.e < kCatch ? Limbs::Up : Limbs::Rest;
                l.face = Face::Open;
                break;
            case Phase::Enjoy: {
                const float u = b.e;
                if (u < 0.22f) {  // head back, beak wide open: it slides in
                    l.head_dy = -6 - 3 * smooth((u - 0.06f) / 0.08f);
                    l.chew = u < 0.08f ? 0.3f : 0.3f + 0.6f * smooth((u - 0.08f) / 0.05f);
                    l.face = Face::Open;
                } else if (u < 0.45f) {  // gulp: head back down, the bulge runs down the throat
                    l.head_dy = -9 * (1 - smooth((u - 0.22f) / 0.12f));
                    l.chew = 0.25f * pulse(u, 0.22f, 0.3f, 0.03f);
                } else {  // happy: flaps and hops three times
                    const float v = (u - 0.45f) / 0.55f;
                    l.limbs = Limbs::Up;
                    l.lift = 5 * std::fabs(std::sin(3 * kPi * v));
                    l.sway = 2 * std::sin(3 * kPi * v);
                }
                break;
            }
            case Phase::Thanks: l.limbs = Limbs::Wave; break;
        }
        return;
    }
    const Canvas& cv = c.cv;
    const Pt beak = at(c, l, 120, 121, true);
    if (b.phase == Phase::Receive) {
        if (b.e < kCatch) {
            const float e = b.e / kCatch;
            const Pt p = fly(e, {beak.x - 2, beak.y - 1}, 34);
            treat(cv, p.x, p.y, kTreatS, r.item, e * 11);
        } else {  // caught: held crosswise in the beak
            treat(cv, beak.x - 1, beak.y + 1, kTreatS, r.item, 0.12f);
            draw::sparkle(cv, beak.x + 14, beak.y - 10, 5 * (1 - (b.e - kCatch) / (1 - kCatch)), hex(kWhite));
        }
    } else if (b.phase == Phase::Enjoy) {
        const float u = b.e;
        if (u < 0.08f) {  // a wiggle in the beak
            treat(cv, beak.x - 1, beak.y + 1, kTreatS, r.item, 0.12f + 0.25f * std::sin(u * 80));
        } else if (u < 0.22f) {  // head back, beak wide: it slides in and is gone
            const float f = smooth((u - 0.08f) / 0.14f);
            treat(cv, beak.x - 1 + 3 * f, beak.y + 1 - 2 * f, kTreatS * (1 - 0.85f * f), r.item, 0.12f + 1.2f * f);
        } else if (u < 0.45f) {  // the bulge in the throat
            const float f = smooth((u - 0.24f) / 0.2f);
            const Pt g = at(c, l, 120, lerp(129, 156, f));
            draw::ellipse(cv, g.x, g.y + 1.2f, 8 * c.s, 6 * c.s, hex(0xC9CFDA));
            draw::ellipse(cv, g.x, g.y, 8 * c.s, 6 * c.s, hex(0xF5F7FA));
        } else {
            props::hearts_rising(cv, beak.x + 30, beak.y - 8, t);
        }
    }
}

void coffee(const VisitCtx& c, MascotLook& l, bool front) {
    const Beat b = c.b;
    const float sips = b.phase == Phase::Enjoy ? std::fmod(b.e * 3, 1.0f) : 0.0f;
    const float sip = b.phase == Phase::Enjoy ? pulse(sips, 0.25f, 0.65f, 0.12f) : 0.0f;
    const float fog = b.phase == Phase::Enjoy ? pulse(sips, 0.5f, 0.98f, 0.12f) : 0.0f;
    if (!front) {
        l.glasses = true;
        if (b.phase == Phase::Notice) l.head_dy = -3 * smooth(b.e);
        if (b.phase == Phase::Receive) { l.head_dy = -3 * (1 - b.e); l.limbs = b.e > 0.55f ? Limbs::Hold : Limbs::Rest; }
        if (b.phase == Phase::Enjoy) { l.limbs = Limbs::Hold; l.head_dy = 9 * sip; l.face = sip > 0.5f ? Face::Happy : Face::Open; }
        if (b.phase == Phase::Thanks) l.limbs = Limbs::Hold;
        return;
    }
    if (b.phase == Phase::Notice) return;
    const Canvas& cv = c.cv;
    const Pt hold = at(c, l, 120, 146);
    const float e = b.phase == Phase::Receive ? clamp01(b.e / 0.8f) : 1.0f;
    const Pt m = e < 1 ? fly(e, hold, 30) : hold;
    props::cocoa_mug(cv, m.x, m.y, 1.0f, c.t);
    if (b.phase == Phase::Receive && e >= 1) draw::sparkle(cv, m.x + 13, m.y - 12, 5 * (1 - (b.e - 0.8f) / 0.2f), hex(kWhite));  // clink
    if (fog > 0) {  // the steam fogs up the glasses
        for (const float gx : {108.0f, 132.0f}) {
            const Pt g = at(c, l, gx, 107, true);
            draw::circle(cv, g.x, g.y, 8.6f * c.s, hex(0xEEF2F8), static_cast<int>(190 * fog));
        }
    }
}

void party(const VisitCtx& c, MascotLook& l, bool front) {
    const Beat b = c.b;
    const float steps = b.e * 16;  // waddle steps over the Enjoy phase
    if (!front) {
        if (b.phase == Phase::Notice || b.phase == Phase::Receive) l.limbs = Limbs::Up;
        if (b.phase == Phase::Enjoy) {
            l.sway = 6 * std::sin(kPi * steps);
            l.lift = 2.5f * std::fabs(std::sin(kPi * steps));
            l.limbs = std::fmod(steps, 2.0f) < 1 ? Limbs::Up : Limbs::Rest;
        }
        if (b.phase == Phase::Thanks) l.limbs = Limbs::Wave;
        return;
    }
    const Canvas& cv = c.cv;
    if (b.phase != Phase::Notice) props::confetti(cv, c.t);
    const Pt brim = at(c, l, 120, 82, true);
    const float w = 46 * c.s;
    if (b.phase == Phase::Notice) return;
    const float e = b.phase == Phase::Receive ? clamp01(b.e / 0.85f) : 1.0f;
    const Pt h = e < 1 ? fly(e, brim, 26) : brim;
    props::party_hat(cv, h.x, h.y, w, c.t);
}

void pet(const VisitCtx& c, MascotLook& l, bool front) {
    const Beat b = c.b;
    const float u = b.phase == Phase::Enjoy ? std::fmod(b.e * 7, 1.0f) : 0.0f;
    const float press = b.phase == Phase::Enjoy ? pulse(u, 0.2f, 0.6f, 0.15f) : 0.0f;
    const float tap = b.phase == Phase::Enjoy ? std::sin(2 * kPi * b.e * 12) : 0.0f;  // the feet tap left, right
    if (!front) {
        if (b.phase == Phase::Notice) l.head_dy = -3 * smooth(b.e);
        if (b.phase == Phase::Receive) l.head_dy = -3 * (1 - b.e);
        if (b.phase == Phase::Enjoy) { l.head_dy = 3 * press; l.sway = 2.2f * tap; l.face = Face::Happy; }
        if (b.phase == Phase::Thanks) l.limbs = Limbs::Wave;
        return;
    }
    if (b.phase == Phase::Notice) return;
    const Canvas& cv = c.cv;
    const Pt top = at(c, l, 122, 76, true);
    float y = top.y;
    if (b.phase == Phase::Receive) y = lerp(-20, top.y - 4, smooth(b.e));
    if (b.phase == Phase::Enjoy) y = top.y + 7 * press - 4 * (1 - press);  // pat, pat: the fingers on the crown
    if (b.phase == Phase::Thanks) y = top.y - 4 - 110 * smooth(b.e * 1.5f);
    props::hand(cv, top.x + 2, y, 1.0f, 0.12f);
    if (b.phase == Phase::Enjoy && std::fabs(tap) > 0.5f) {
        const float side = tap > 0 ? -1.0f : 1.0f;  // next to the foot that is up
        const Pt foot = at(c, l, side < 0 ? 98 : 142, 186);
        taps(cv, foot.x + side * 8 * c.s, foot.y + l.lift * c.s, side, static_cast<int>(256 * (std::fabs(tap) - 0.5f) * 2));
    }
}

void play(const VisitCtx& c, MascotLook& l, bool front) {
    const Beat b = c.b;
    const float k = clamp01(c.in.react.k);
    // four rallies over Receive and Enjoy: in from the top left, batted back by the raised right flipper
    const bool rally = b.phase == Phase::Receive || b.phase == Phase::Enjoy;
    const float pk = (k - kNoticeEnd) / (kEnjoyEnd - kNoticeEnd);
    const float u = rally ? std::fmod(pk * 4, 1.0f) : 0.0f;
    constexpr float kHit = 0.5f;
    if (!front) {
        if (b.phase == Phase::Notice) l.head_dy = -3 * smooth(b.e);
        if (rally) {
            l.head_dy = -4;
            l.limbs = u > kHit - 0.08f && u < kHit + 0.14f ? Limbs::Wave : Limbs::Rest;
            l.sway = 3 * pulse(u, kHit - 0.12f, kHit + 0.1f, 0.08f);
            l.face = u > kHit && u < 0.95f ? Face::Happy : Face::Open;
        }
        if (b.phase == Phase::Thanks) l.limbs = Limbs::Up;
        return;
    }
    if (!rally) return;
    const Canvas& cv = c.cv;
    const Pt tip = at(c, l, 188, 86);  // the raised flipper's tip
    if (u < kHit) {
        const Pt p = fly(u / kHit, tip, 16);
        props::ball(cv, p.x, p.y, 1.3f, props::kBallSnow, u * 9);
    } else {
        const float e = (u - kHit) / (1 - kHit);
        const Pt p = fly(1 - e, tip, 30);  // back on a higher arc
        props::ball(cv, p.x, p.y, 1.3f, props::kBallSnow, -e * 9);
        if (e < 0.25f) {  // a puff of snow where it hit
            const int a = static_cast<int>(256 * (1 - e / 0.25f));
            for (int i = 0; i < 4; ++i) {
                const float an = static_cast<float>(i) * kPi / 2 + 0.6f;
                draw::circle(cv, tip.x + std::cos(an) * (5 + 26 * e), tip.y + std::sin(an) * (5 + 26 * e), 2.2f, hex(kWhite), a);
            }
        }
    }
}

void water(const VisitCtx& c, MascotLook& l, bool front) {
    const Beat b = c.b;
    const float tilt = b.phase == Phase::Enjoy ? pulse(std::fmod(b.e * 2, 1.0f), 0.1f, 0.85f, 0.15f) : 0.0f;
    const float grow = b.phase == Phase::Enjoy ? b.e : b.phase == Phase::Thanks ? 1.0f : 0.0f;
    if (!front) {
        if (b.phase == Phase::Notice) l.head_dy = -3 * smooth(b.e);
        if (b.phase == Phase::Enjoy) { l.sway = -3.5f * tilt; l.head_dy = 3 * tilt; }
        if (b.phase == Phase::Thanks) l.limbs = Limbs::Wave;
        flower_bed(c.cv, grow, c.t);
        return;
    }
    if (b.phase == Phase::Notice) return;
    // its own can, the handle in the left flipper's tip, the spout over the flowers
    const Pt tip = at(c, l, 66, 162);
    const Pt hold{tip.x - 2, tip.y + 12};
    const float e = b.phase == Phase::Receive ? clamp01(b.e / 0.8f) : 1.0f;
    const Pt p = e < 1 ? fly(e, hold, 24) : hold;
    props::watering_can(c.cv, p.x, p.y, 1.05f, tilt, c.t);
}

void goodnight(const VisitCtx& c, MascotLook& l, bool front) {
    const Beat b = c.b;
    const bool asleep = b.phase == Phase::Enjoy || b.phase == Phase::Thanks;
    if (!front) {
        l.glasses = true;  // it was reading
        if (b.phase == Phase::Notice) l.head_dy = -3 * smooth(b.e);
        if (b.phase == Phase::Receive) { l.head_dy = -3 * (1 - b.e); l.glasses_up = b.e > 0.7f; }
        if (asleep) {
            l.glasses_up = true;
            l.limbs = Limbs::Hold;  // flippers folded
            l.head_dy = 3 + 1.5f * std::sin(2 * kPi * mdraw::ph(c.t, 4000));  // nodding while it breathes
        }
        return;
    }
    if (b.phase == Phase::Notice) return;
    const Canvas& cv = c.cv;
    const Pt brim = at(c, l, 119, 77, true);
    const float e = b.phase == Phase::Receive ? clamp01(b.e / 0.7f) : 1.0f;
    const Pt h = e < 1 ? fly(e, brim, 24) : brim;
    props::nightcap(cv, h.x, h.y, 40 * c.s);
    if (asleep) zzz(cv, brim.x + 24, brim.y + 4, c.t);
}

void gift(const VisitCtx& c, MascotLook& l, bool front, const Reaction& r) {
    const Beat b = c.b;
    if (!front) {
        if (b.phase == Phase::Notice) l.head_dy = -3 * smooth(b.e);
        if (b.phase == Phase::Receive) { l.head_dy = -3 + 8 * smooth(b.e); l.limbs = b.e > 0.55f ? Limbs::Hold : Limbs::Rest; }
        if (b.phase == Phase::Enjoy) {
            l.limbs = Limbs::Hold;
            l.head_dy = 5 * (1 - smooth((b.e - 0.4f) / 0.15f));  // looks at it, then at you
            l.face = b.e < 0.4f ? Face::Open : Face::Happy;
            if (r.new_gift && b.e > 0.55f) l.lift = 4 * std::fabs(std::sin((b.e - 0.55f) / 0.45f * 2 * kPi));
        }
        if (b.phase == Phase::Thanks) l.limbs = Limbs::Hold;
        return;
    }
    if (b.phase == Phase::Notice) return;
    const Canvas& cv = c.cv;
    const Pt hold = at(c, l, 120, 144);
    const float e = b.phase == Phase::Receive ? clamp01(b.e / 0.8f) : 1.0f;
    const Pt p = e < 1 ? fly(e, hold, 30) : hold;
    props::gift_icon(cv, p.x, p.y, 2.2f, r.item);
    if (b.phase == Phase::Enjoy && b.e > 0.4f) {
        const float tw = std::fabs(std::sin(static_cast<float>(c.t) / 220.0f));
        draw::sparkle(cv, p.x + 14, p.y - 12, 3 + 3 * tw, hex(0xFFF7B0));
        draw::sparkle(cv, p.x - 15, p.y - 4, 2 + 3 * (1 - tw), hex(kWhite));
    }
}

}  // namespace

void visit_penguin(const VisitCtx& ctx, MascotLook& look, bool front) noexcept {
    const Reaction& r = ctx.in.react.r;
    switch (r.action) {
        case Action::Feed: feed(ctx, look, front, r); break;
        case Action::Coffee: coffee(ctx, look, front); break;
        case Action::Party: party(ctx, look, front); break;
        case Action::Pet: pet(ctx, look, front); break;
        case Action::Play: play(ctx, look, front); break;
        case Action::Water: water(ctx, look, front); break;
        case Action::GoodNight: goodnight(ctx, look, front); break;
        case Action::Gift: gift(ctx, look, front, r); break;
    }
    // you're back / a new level: it flaps and hops while it notices you
    if (!front && ctx.b.phase == Phase::Notice && (r.welcome_back || r.level_up)) {
        look.limbs = Limbs::Up;
        look.lift = 4 * std::fabs(std::sin(2 * kPi * ctx.b.e));
        look.face = Face::Happy;
    }
}

}  // namespace screen
