// screen: the stag's visit, see visit_view.hpp. Pure C++.
//
// The stag has no arms: what the owner brings lands on the ground, on a tree stump or on its antlers, and it uses
// its head (head_dy, sway), its ears (limbs) and its jaw (chew). Things fly in from the top left (the phone).
//   feed     apple / chestnut / blackberry lands at its hooves, it bows down and picks it up, three bites
//            (too full: it looks at it, shakes its head, round belly)
//   coffee   a mug lands on a tree stump at the right, it leans over to sip twice, a foam moustache
//   party    a party hat between the antlers, fairy lights from tine to tine, nodding to the beat, confetti
//   pet      a hand scratches its forehead, the ears flop out and flick
//   play     a football: headers, the ball goes up and comes back three times, then rolls away
//   water    a watering can hangs on the left antler, it bows and waters a flower pot on a stump, which grows
//   night    a nightcap on an antler tip, it lies down, Zzz
//   gift     the gift hangs from the right antler like an ornament and swings, it admires it
#include <algorithm>
#include <cmath>

#include "screen/core/draw.hpp"
#include "screen/core/mascot_draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/props.hpp"
#include "screen/core/visit_view.hpp"

namespace screen::mdraw {
[[nodiscard]] Pt stag_head_pt(const MascotLook& l, Pt q) noexcept;  // mascot_stag.cpp
}

namespace screen {
namespace {

using draw::hex;
using draw::Pt;
using mdraw::kPi;
using mdraw::P;

constexpr float kGround = 197;                  // where things lie on the grass in front of it (design units)
constexpr Pt kFrom{-40, 4};                     // things fly in from the top left, off the screen
constexpr Pt kStump{170, kGround};              // the coffee stump (right), its foot
constexpr float kStumpTop = 160;
constexpr Pt kPot{56, 150};                     // the flower pot on its stump (left), the rim
constexpr Pt kTineL{86, 50}, kTineR{154, 50};   // the outer tine tips
constexpr Pt kTipR{142, 46};                    // the right beam tip

float clamp01(float x) noexcept { return std::clamp(x, 0.0f, 1.0f); }
float smooth(float x) noexcept { x = clamp01(x); return x * x * (3 - 2 * x); }
float lerp(float a, float b, float u) noexcept { return a + (b - a) * u; }
float bump(float x) noexcept { return std::sin(kPi * clamp01(x)); }  // 0 -> 1 -> 0
// 1 between a and b, easing in and out over `w`
float window(float x, float a, float b, float w) noexcept { return std::min(smooth((x - a) / w), smooth((b - x) / w)); }
float frac(float x) noexcept { return x - std::floor(x); }
float ph(std::uint32_t t, std::uint32_t period) noexcept { return mdraw::ph(t, period); }
float wave(std::uint32_t t, std::uint32_t period) noexcept { return mdraw::wave(t, period); }

// The flight in from the top left: eased, with a little arc.
Pt fly(float e, Pt to, float arc = 26) {
    const float u = 1 - (1 - clamp01(e)) * (1 - clamp01(e));
    return {lerp(kFrom.x, to.x, u), lerp(kFrom.y, to.y, u) - arc * std::sin(kPi * u)};
}

// ---- props (design units, drawn with P) -------------------------------------------------------------------------

// Apple / chestnut / blackberry centred at (x, y), `bites` 0..2 taken (3 = gone), size `r` (~7).
void treat(const P& p, float x, float y, float r, int item, int bites) {
    if (bites >= 3) return;
    switch (item) {
        default:
        case 0: {  // a red apple with a leaf; bites show the cream flesh
            p.line(x, y - r * 0.8f, x + r * 0.2f, y - r * 1.3f, 0.9f, 0x5A3A1A);
            p.ellipse(x + r * 0.55f, y - r * 1.15f, r * 0.45f, r * 0.2f, 0x58B848, -30);
            p.oellipse(x, y, r * 1.05f, r, 0xD8343A, 0x8E1A22);
            p.circle(x - r * 0.4f, y - r * 0.35f, r * 0.25f, 0xFFFFFF, 160);
            if (bites >= 1) p.ellipse(x + r * 0.95f, y + r * 0.1f, r * 0.45f, r * 0.6f, 0xF6EBC8);
            if (bites >= 2) p.ellipse(x - r * 0.95f, y + r * 0.1f, r * 0.45f, r * 0.6f, 0xF6EBC8);
            break;
        }
        case 1: {  // a glossy chestnut, lighter base; smaller with each bite
            const float s = r * (1 - 0.25f * static_cast<float>(bites));
            p.oellipse(x, y, s * 1.05f, s * 0.95f, 0x8A4A26, 0x4A2410);
            p.ellipse(x, y + s * 0.55f, s * 0.8f, s * 0.35f, 0xD9B48A);
            p.circle(x - s * 0.35f, y - s * 0.35f, s * 0.22f, 0xFFFFFF, 170);
            break;
        }
        case 2: {  // a blackberry: dark drupelets, a green cap; smaller with each bite
            const float s = r * (1 - 0.25f * static_cast<float>(bites)) * 0.42f;
            p.ellipse(x - s * 0.8f, y - s * 2.5f, s * 1.3f, s * 0.5f, 0x58B848, 25);
            p.ellipse(x + s * 0.8f, y - s * 2.5f, s * 1.3f, s * 0.5f, 0x58B848, -25);
            static constexpr float kX[7] = {-1.1f, 1.1f, -2.1f, 0.0f, 2.1f, -1.1f, 1.1f};
            static constexpr float kY[7] = {-1.6f, -1.6f, 0.0f, 0.0f, 0.0f, 1.6f, 1.6f};
            for (int i = 0; i < 7; ++i) p.ocircle(x + kX[i] * s, y + kY[i] * s, s * 1.25f, 0x3A1A4A, 0x1A0A24);
            p.circle(x - s * 0.6f, y - s * 0.6f, s * 0.5f, 0xB08AD0, 200);
            break;
        }
    }
}

// A tree stump standing on (x, base), its top at `top`.
void stump(const P& p, float x, float base, float top, float w) {
    p.ellipse(x, base, w + 4, 3.5f, 0x5E3C24);                 // roots
    p.box(x - w, top, x + w, base, 0x9A6A44);
    p.line(x - w * 0.4f, top + 6, x - w * 0.4f, base - 4, 0.8f, 0x6E4428);  // bark
    p.line(x + w * 0.45f, top + 10, x + w * 0.45f, base - 2, 0.8f, 0x6E4428);
    p.ellipse(x, top, w, w * 0.32f, 0xD9B07A);
    p.ellipse(x, top, w * 0.55f, w * 0.17f, 0xB8894F);           // a ring
}

// A watering can hanging by its handle from (x, y), spout to the left, turned nose-down by `tilt` 0..1.
// Returns the tip of the spout.
Pt can(const P& p, float x, float y, float tilt) {
    constexpr std::uint32_t kCan = 0x6FB5D9, kCanDark = 0x3C7FA6;
    const float a = -1.0f * clamp01(tilt), ca = std::cos(a), sa = std::sin(a);
    // the handle hangs from the tine; the can's middle is below it
    const Pt c{x, y + 12};
    auto r = [&](float dx, float dy) { return Pt{c.x + dx * ca - dy * sa, c.y + dx * sa + dy * ca}; };
    const Pt s0 = r(-9, 1), s1 = r(-22, -8), h0 = r(-5, -8), h1 = r(5, -8);
    p.line(x, y, h0.x, h0.y, 1.0f, kCanDark);
    p.line(x, y, h1.x, h1.y, 1.0f, kCanDark);
    p.line(s0.x, s0.y, s1.x, s1.y, 2.6f, kCanDark);
    p.line(s0.x, s0.y, s1.x, s1.y, 1.6f, kCan);
    p.ellipse(c.x, c.y, 12, 9, kCanDark, a / mdraw::kDeg);
    p.ellipse(c.x, c.y, 10.8f, 7.8f, kCan, a / mdraw::kDeg);
    p.ellipse(c.x - 3, c.y - 4, 4, 1.4f, 0xCDEBFA, a / mdraw::kDeg);
    p.circle(s1.x, s1.y, 3.2f, kCanDark);
    return s1;
}

// A terracotta pot whose rim is centred at (x, y), a flower growing by g 0..1.
void pot(const P& p, float x, float y, float g, std::uint32_t t) {
    const float h = 4 + 26 * g, sw = 0.6f * std::sin(static_cast<float>(t) / 500.0f);
    p.line(x, y, x + sw, y - h, 1.1f, 0x3E8E3A);
    if (g > 0.25f) p.ellipse(x - 4, y - h * 0.45f, 4, 1.8f, 0x58B848, -30);
    if (g > 0.45f) p.ellipse(x + 4, y - h * 0.65f, 4, 1.8f, 0x58B848, 30);
    if (g > 0.7f) {  // the flower opens
        const float b = 2 + 4 * smooth((g - 0.7f) / 0.3f);
        for (int i = 0; i < 5; ++i) {
            const float an = static_cast<float>(i) * 2 * kPi / 5;
            p.circle(x + sw + std::cos(an) * b * 0.8f, y - h + std::sin(an) * b * 0.8f, b * 0.6f, 0xFF8FB8);
        }
        p.circle(x + sw, y - h, b * 0.45f, 0xFFD24A);
    }
    const Pt body[4] = {{x - 10, y}, {x + 10, y}, {x + 7, y + 14}, {x - 7, y + 14}};
    p.poly(body, 4, 0xC8643C);
    p.box(x - 11, y - 3, x + 11, y + 1, 0xA84E2C);
}

// Confetti falling over the whole screen (screen pixels).
void confetti(const Canvas& cv, std::uint32_t t) {
    static constexpr std::uint32_t kCol[4] = {0xFFD24A, 0xFF7FB0, 0x8AD4FF, 0x9AE07A};
    for (int i = 0; i < 12; ++i) {
        const float f = frac(ph(t, 3400) + static_cast<float>(i) * 0.37f);
        const float x = 30 + static_cast<float>((i * 53) % 180) + 6 * std::sin(f * 9 + static_cast<float>(i));
        const float y = 20 + f * 160;
        draw::ellipse(cv, x, y, 2.6f, 1.2f, hex(kCol[i & 3]), f * 12 + static_cast<float>(i));
    }
}

// ---- the poses --------------------------------------------------------------------------------------------------

// What each phase does to the head in general: looks up at Notice (a hop for news), a nod and an ear wave at Thanks.
void base_pose(const VisitCtx& c, MascotLook& l) {
    const Reaction& r = c.in.react.r;
    const float e = c.b.e;
    if (c.b.phase == Phase::Notice) {
        l.head_dy = -4 * bump(e);
        l.limbs = Limbs::Up;
        if (r.welcome_back || r.level_up) l.lift = 7 * bump(e);
    } else if (c.b.phase == Phase::Thanks) {
        l.head_dy = 2.5f * bump(frac(e * 2));
        l.limbs = Limbs::Wave;
    }
}

// The treat: where it is and how much is left, for the feed pose and the props.
struct Meal {
    Pt at;
    bool in_mouth;
    int bites;
};

void feed_pose(const VisitCtx& c, MascotLook& l, Meal& m) {
    const Reaction& r = c.in.react.r;
    const float e = c.b.e;
    const Pt ground{120, kGround - 4};
    m = {ground, false, 0};
    switch (c.b.phase) {
        case Phase::Notice: m.bites = 3; break;  // not here yet
        case Phase::Receive:
            m.at = e < 0.8f ? fly(e / 0.8f, ground) : Pt{ground.x, ground.y - 6 * bump((e - 0.8f) / 0.2f)};  // a bounce
            l.head_dy = 6 * smooth(e);
            l.sway = -2 * (1 - e);
            break;
        case Phase::Enjoy:
            if (r.too_full) {  // looks at it, shakes its head: no more
                l.head_dy = 6;
                l.sway = 6 * std::sin(static_cast<float>(c.t) / 110.0f) * window(e, 0.15f, 0.6f, 0.06f);
                l.limbs = Limbs::Pat;
                l.cheeks = true;
                break;
            }
            if (e < 0.08f) {  // bows down to it
                l.head_dy = lerp(6, 26, smooth(e / 0.08f));
            } else {  // picks it up and chews, three bites
                l.head_dy = e < 0.16f ? lerp(26, 12, smooth((e - 0.08f) / 0.08f)) : 12 + std::sin(static_cast<float>(c.t) / 300.0f);
                m.in_mouth = true;
                m.bites = std::clamp(static_cast<int>((e - 0.16f) / 0.2f), 0, 3);
                l.chew = e < 0.92f ? std::sin(static_cast<float>(c.t) / 90.0f) : 0.0f;
                l.cheeks = m.bites >= 2 && e < 0.95f;
            }
            if (e > 0.85f) l.head_dy = lerp(l.head_dy, 0, smooth((e - 0.85f) / 0.15f));
            break;
        case Phase::Thanks: m.bites = r.too_full ? 0 : 3; break;
    }
    if (m.in_mouth) m.at = mdraw::stag_head_pt(l, {120, 124 + l.chew});
}

// The sips: 0..1 how far it leans over to the mug.
float sip(const VisitCtx& c) {
    if (c.b.phase != Phase::Enjoy) return 0;
    return window(c.b.e, 0.1f, 0.38f, 0.08f) + window(c.b.e, 0.55f, 0.82f, 0.08f);
}

// The football: where it is (design units) and whether the head just hit it.
struct Kick {
    Pt at;
    float hit;  // 1 at the header, fading
};

Kick football(const VisitCtx& c) {
    const Pt head{120, 58};
    switch (c.b.phase) {
        case Phase::Notice: return {{kFrom.x, kFrom.y}, 0};
        case Phase::Receive: return {fly(c.b.e, head, 14), 0};
        case Phase::Enjoy: {
            const float n = c.b.e * 3, f = frac(n);
            const int i = std::min(2, static_cast<int>(n));
            const float x0 = i == 0 ? 120.0f : (i == 1 ? 132.0f : 108.0f), x1 = i == 0 ? 132.0f : (i == 1 ? 108.0f : 120.0f);
            const Pt from{x0, head.y}, to{x1, head.y};
            return {{lerp(from.x, to.x, f), head.y - 22 * bump(f)}, std::max(0.0f, 1 - f / 0.15f)};
        }
        case Phase::Thanks: {  // the last one rolls away to the left
            const float u = smooth(c.b.e * 1.4f);
            return {{lerp(120, 70, u), lerp(head.y, kGround - 6, u) - 30 * bump(u) * (1 - u)}, std::max(0.0f, 1 - c.b.e / 0.1f)};
        }
    }
    return {{kFrom.x, kFrom.y}, 0};
}

// The watering: 0..1 how far it bows and tips the can.
float pour(const VisitCtx& c) {
    if (c.b.phase != Phase::Enjoy) return 0;
    return window(c.b.e, 0.08f, 0.42f, 0.08f) + window(c.b.e, 0.55f, 0.88f, 0.08f);
}

// How far the flower has grown, 0..1.
float growth(const VisitCtx& c) {
    switch (c.b.phase) {
        case Phase::Notice: case Phase::Receive: return 0.05f;
        case Phase::Enjoy: return 0.05f + 0.95f * smooth((c.b.e - 0.1f) / 0.8f);
        case Phase::Thanks: return 1;
    }
    return 1;
}

}  // namespace

void visit_stag(const VisitCtx& c, MascotLook& l, bool front) noexcept {
    const Reaction& r = c.in.react.r;
    const Beat b = c.b;
    const float e = b.e;
    const std::uint32_t t = c.t;
    const P p{c.cv, c.cx, c.cy, c.s};
    const P g{c.cv, c.cx, c.cy + l.lift * c.s, c.s};  // the ground does not hop with the stag
    auto head = [&](Pt q) { return mdraw::stag_head_pt(l, q); };
    auto arrive = [&](Pt to, Pt& out) {  // in flight during Receive, there afterwards; false before it comes
        if (b.phase == Phase::Notice) return false;
        out = b.phase == Phase::Receive ? fly(e, to) : to;
        return true;
    };

    if (!front) {  // ---- the pose, and what stands behind it
        base_pose(c, l);
        switch (r.action) {
            case Action::Feed: {
                Meal m{};
                feed_pose(c, l, m);
                break;
            }
            case Action::Coffee: {
                const float s = sip(c);
                if (b.phase == Phase::Receive) l.sway = 3 * smooth(e);
                if (s > 0) { l.sway = 24 * s; l.head_dy = 20 * s; }
                if (b.phase == Phase::Enjoy && s < 0.5f) l.limbs = Limbs::Up;
                break;
            }
            case Action::Party:
                if (b.phase == Phase::Enjoy || b.phase == Phase::Thanks) {
                    const float beat = ph(t, 520), calm = b.phase == Phase::Thanks ? 0.4f : 1.0f;
                    l.head_dy = 4 * bump(beat) * calm;
                    l.sway = 6 * wave(t, 2080) * calm;
                    l.lift = (c.in.react.r.level >= 3 ? 3.0f : 1.5f) * bump(beat) * calm;
                    if (b.phase == Phase::Enjoy) l.limbs = Limbs::Up;
                }
                break;
            case Action::Pet:
                if (b.phase == Phase::Receive) l.head_dy = -2 * smooth(e);
                if (b.phase == Phase::Enjoy) {
                    l.head_dy = -2;
                    l.sway = 3 * wave(t, 1400);
                    l.limbs = Limbs::Pat;
                }
                break;
            case Action::Play: {
                const Kick k = football(c);
                if (b.phase == Phase::Receive) l.head_dy = e > 0.75f ? 3 * bump((e - 0.75f) / 0.25f) : 0;  // gets ready
                if (b.phase == Phase::Enjoy) {
                    const float f = frac(e * 3);
                    l.head_dy = -6 * k.hit + (f > 0.8f ? 3 * bump((f - 0.8f) / 0.2f) : 0.0f);
                    l.sway = (k.at.x - 120) * 0.5f;
                    l.limbs = Limbs::Up;
                }
                if (b.phase == Phase::Thanks) l.head_dy -= 6 * k.hit;
                break;
            }
            case Action::Water: {
                const float w = pour(c);
                if (w > 0) l.head_dy = 22 * w;
                if (b.phase == Phase::Enjoy && w < 0.3f) l.limbs = Limbs::Up;
                stump(g, kPot.x, kGround, kPot.y + 14, 10);
                pot(g, kPot.x, kPot.y, growth(c), t);
                break;
            }
            case Action::GoodNight: {
                float down = 0;
                if (b.phase == Phase::Receive) { l.chew = e > 0.5f ? std::sin(kPi * (e - 0.5f) * 2) : 0.0f; }  // a yawn
                if (b.phase == Phase::Enjoy) down = smooth(e / 0.15f);
                if (b.phase == Phase::Thanks) down = 1;
                if (down > 0) {
                    l.lift = -10 * down + 0.8f * wave(t, 3600) * down;
                    l.head_dy = 8 * down;
                    l.limbs = Limbs::Pat;
                }
                break;
            }
            case Action::Gift:
                if (b.phase == Phase::Enjoy) {
                    l.sway = 5 * window(e, 0.05f, 0.7f, 0.1f);
                    l.limbs = Limbs::Up;
                }
                break;
        }
        return;
    }

    // ---- props in front (c includes the lift; g is the ground)
    switch (r.action) {
        case Action::Feed: {
            Meal m{};
            MascotLook probe = l;  // the pose is already set: only the treat's place is needed
            feed_pose(c, probe, m);
            const P& at = m.in_mouth ? p : g;
            if (!m.in_mouth && m.bites < 3) at.ellipse(m.at.x, kGround + 2, 7, 2, 0x2E4A22, 0, 90);  // its shadow
            treat(at, m.at.x, m.at.y, 7, r.item, m.bites);
            if (m.in_mouth && m.bites > 0 && b.phase == Phase::Enjoy) {  // crumbs after each bite
                const float since = frac((e - 0.16f) / 0.2f);
                if (since < 0.3f)
                    for (int i = 0; i < 2; ++i)
                        p.circle(m.at.x + (i ? 1.0f : -1.0f) * (6 + since * 20), m.at.y + 4 + since * 50, 1.6f,
                                 r.item == 0 ? 0xF6EBC8 : r.item == 1 ? 0xD9B48A : 0x3A1A4A);
            }
            if (r.too_full && (b.phase == Phase::Enjoy || b.phase == Phase::Thanks)) {  // a round, full belly
                p.oellipse(120, 165, 27, 24, 0xD49A68, 0x9A5F3B);
                p.circle(110, 156, 4, 0xFFFFFF, 110);
            }
            break;
        }
        case Action::Coffee: {
            stump(g, kStump.x, kStump.y, kStumpTop, 12);
            Pt mug{};
            if (arrive({kStump.x - 2, kStumpTop - 8}, mug)) {
                const float sx = c.X(mug.x), sy = c.Y(mug.y) + l.lift * c.s;
                props::cocoa_mug(c.cv, sx, sy, 0.7f, t);
                if (b.phase == Phase::Enjoy && e < 0.12f)  // clink!
                    draw::sparkle(c.cv, sx + 8, sy - 10, 5, hex(0xFFFFFF), static_cast<int>(256 * (1 - e / 0.12f)));
            }
            const bool foam = (b.phase == Phase::Enjoy && e > 0.32f) || (b.phase == Phase::Thanks && e < 0.5f);
            if (foam) {  // a milk-foam moustache under the nose
                const Pt q = head({120, 113});
                p.oellipse(q.x, q.y + 0.5f, 10, 3, 0xFFFFFF, 0xB89A7A);
                p.circle(q.x - 8, q.y + 1.5f, 2.8f, 0xFFFFFF);
                p.circle(q.x + 8, q.y + 1.5f, 2.8f, 0xFFFFFF);
            }
            break;
        }
        case Action::Party: {
            if (b.phase != Phase::Notice && !(b.phase == Phase::Receive && e < 0.6f)) {  // lights from tine to tine
                const Pt l0 = head(kTineL), l1 = head(kTineR);
                props::fairy_lights(c.cv, c.X(l0.x), c.X(l1.x), c.Y((l0.y + l1.y) / 2), t);
            }
            Pt hat{};  // the hat in front of the lights, between the antlers
            const Anchors a = mascot_anchors(Mascot::Stag);
            if (arrive(head(a.hat), hat)) props::party_hat(c.cv, c.X(hat.x), c.Y(hat.y), a.hat_w * c.s, t);
            if (b.phase == Phase::Enjoy || b.phase == Phase::Thanks) confetti(c.cv, t);
            if (r.level >= 3 && b.phase == Phase::Enjoy) {  // best friends: sparkles around
                for (int i = 0; i < 4; ++i) {
                    const float an = static_cast<float>(i) * kPi / 2 + static_cast<float>(t) / 400.0f;
                    draw::sparkle(c.cv, c.X(120) + std::cos(an) * 50, c.Y(108) + std::sin(an) * 44,
                                  4 + 3 * std::fabs(std::sin(static_cast<float>(t) / 200.0f + static_cast<float>(i))),
                                  hex(i & 1 ? 0xFFE27A : 0xFFFFFF));
                }
            }
            break;
        }
        case Action::Pet: {
            if (b.phase == Phase::Notice) break;
            const Pt fore = head({120, 76});
            float x = c.X(fore.x), y = c.Y(fore.y), ang = -0.35f;
            if (b.phase == Phase::Receive) {  // reaches down from the top left
                const float u = smooth(e);
                x = lerp(40, x, u); y = lerp(-10, y, u); ang = lerp(-0.9f, -0.35f, u);
            } else if (b.phase == Phase::Enjoy) {  // scratch, scratch
                x += 5 * std::sin(static_cast<float>(t) / 70.0f);
                y += 1.5f * std::fabs(std::sin(static_cast<float>(t) / 70.0f));
                ang += 0.12f * std::sin(static_cast<float>(t) / 70.0f);
            } else {  // lifts away
                const float u = smooth(e * 1.5f);
                y = lerp(y, -30, u); x = lerp(x, 60, u);
            }
            props::hand(c.cv, x, y, 0.9f, ang);
            if (b.phase == Phase::Enjoy) props::hearts_rising(c.cv, c.X(162), c.Y(86), t);
            break;
        }
        case Action::Play: {
            const Kick k = football(c);
            if (b.phase == Phase::Notice) break;
            const P& at = b.phase == Phase::Thanks ? g : p;
            if (b.phase == Phase::Thanks) at.ellipse(k.at.x, kGround + 2, 8, 2, 0x2E4A22, 0, 80);
            props::ball(c.cv, at.X(k.at.x), at.Y(k.at.y), 1.0f, props::kBallFootball, static_cast<float>(t) / 120.0f);
            if (k.hit > 0.3f) draw::sparkle(c.cv, at.X(k.at.x + 9), at.Y(k.at.y + 6), 3 + 4 * k.hit, hex(0xFFF7B0));
            break;
        }
        case Action::Water: {
            const float w = pour(c);
            Pt hook{};
            const Pt tine = head(kTineL);
            if (!arrive(tine, hook)) break;
            float swing = 0;
            if (b.phase == Phase::Enjoy && e < 0.1f) swing = 0.4f * std::sin(static_cast<float>(t) / 90.0f) * (1 - e / 0.1f);
            const Pt tip = can(p, hook.x, hook.y, b.phase == Phase::Receive ? 0.0f : std::max(w, swing));
            if (w > 0.6f) {  // a shower of drops from the spout down to the pot
                const float rim_y = kPot.y + l.lift;
                for (int i = 0; i < 6; ++i) {
                    const float q = frac(ph(t, 700) + static_cast<float>(i) / 6.0f);
                    const float x = lerp(tip.x - 2, kPot.x + static_cast<float>(i % 3) * 3 - 3, q), y = lerp(tip.y + 2, rim_y - 4, q);
                    p.circle(x, y, 2.0f, 0x6FC4F5, static_cast<int>(250 * bump(q * 0.9f + 0.05f)));
                }
            }
            if (b.phase == Phase::Thanks)  // it blooms
                draw::sparkle(c.cv, g.X(kPot.x + 8), g.Y(kPot.y - 34), 3 + 3 * std::fabs(wave(t, 900)), hex(0xFFF7B0));
            break;
        }
        case Action::GoodNight: {
            Pt cap{};
            const Pt tip = head(kTipR);
            if (arrive({tip.x, tip.y + 5}, cap)) props::nightcap(c.cv, c.X(cap.x), c.Y(cap.y), 18);
            if (b.phase == Phase::Enjoy || b.phase == Phase::Thanks) {
                const Pt hd = head({158, 98});
                for (int i = 0; i < 3; ++i) {  // Zzz
                    const float z = ph(t + static_cast<std::uint32_t>(i) * 1100u, 3300);
                    if (z > 0.85f || (b.phase == Phase::Enjoy && e < 0.15f)) continue;
                    draw_text(c.cv, static_cast<int>(c.X(hd.x) + 4 + z * 22), static_cast<int>(c.Y(hd.y) - z * 26),
                              1 + (z > 0.3f) + (z > 0.6f), hex(0xE8E8FF), "Z");
                }
            }
            break;
        }
        case Action::Gift: {
            Pt hook{};
            const Pt tine = head(kTineR);
            if (!arrive(tine, hook)) break;
            float swing = 0.25f * std::sin(static_cast<float>(t) / 260.0f);
            if (b.phase == Phase::Receive) swing = 0;
            if (b.phase == Phase::Enjoy) swing *= 1 + 1.5f * std::max(0.0f, 1 - e / 0.3f);
            constexpr float kLen = 20;
            const Pt gift{hook.x + std::sin(swing) * kLen, hook.y + std::cos(swing) * kLen};
            if (b.phase != Phase::Receive) p.line(hook.x, hook.y, gift.x, gift.y - 9, 0.7f, 0xFF6F91);
            props::gift_icon(c.cv, c.X(gift.x), c.Y(gift.y), 2.2f, r.item);
            if (b.phase == Phase::Enjoy && ph(t, 1500) < 0.4f)
                draw::sparkle(c.cv, c.X(gift.x + 11), c.Y(gift.y - 8), 3 + 5 * bump(ph(t, 1500) / 0.4f), hex(0xFFF7B0));
            break;
        }
    }
}

}  // namespace screen
