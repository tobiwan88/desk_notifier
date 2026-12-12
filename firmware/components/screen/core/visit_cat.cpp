// screen: the cat's visit, see visit_view.hpp. Her small black dog sits on her right and joins in: begs at
// feeding time and gets a bone, jumps at the party in a little hat, chases the yarn ball, sleeps at night.
// The raised paw is the cat's trademark; the lower paw takes and holds things (Limbs::Hold, see mascot_cat.cpp).
// Pure C++.
#include <algorithm>
#include <cmath>

#include "screen/core/draw.hpp"
#include "screen/core/mascot_draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/props.hpp"
#include "screen/core/visit_view.hpp"

namespace screen::mdraw {
// mascot_cat.cpp: where the cat's paws are for a pose, design units
Pt cat_high_paw(const MascotLook& l, std::uint32_t t) noexcept;
Pt cat_low_paw(const MascotLook& l, std::uint32_t t) noexcept;
}  // namespace screen::mdraw

namespace screen {
namespace {

using draw::hex;
using draw::Pt;
using mdraw::kPi;
using mdraw::wave;

float smooth(float k) noexcept { k = std::clamp(k, 0.0f, 1.0f); return k * k * (3 - 2 * k); }
float pulse(float k, float a, float b, float edge) noexcept { return std::min(smooth((k - a) / edge), smooth((b - k) / edge)); }
float frac(float v) noexcept { return v - std::floor(v); }

constexpr Pt kFrom{30, 56};  // things from the phone come in from the top left (screen px)
constexpr float kDogS = 0.9f, kDogX = 178, kGround = 172;  // the dog, and where its feet touch the hill (screen px)
// The visit page centres the animal a little above the hill; the cat sits down on it (a constant MascotLook::lift,
// design units: her feet at y 170 instead of 156).
constexpr float kSeat = -20;

// A flight from `a` to `b` (screen px) over an arc `h` px high, e = 0..1.
Pt fly(Pt a, Pt b, float e, float h) noexcept {
    e = std::clamp(e, 0.0f, 1.0f);
    return {a.x + (b.x - a.x) * e, a.y + (b.y - a.y) * e - std::sin(kPi * e) * h};
}

// Small rotated drawings in the props' Icon style: (u, v) in local units, scaled by s, turned by ang.
struct Ico {
    const Canvas& cv;
    float x, y, s, ca, sa;
    Ico(const Canvas& c, float px, float py, float sc, float ang) noexcept : cv(c), x(px), y(py), s(sc), ca(std::cos(ang)), sa(std::sin(ang)) {}
    Pt P(float u, float v) const noexcept { return {x + (u * ca - v * sa) * s, y + (u * sa + v * ca) * s}; }
    float ang() const noexcept { return std::atan2(sa, ca); }
    void disc(float u, float v, float r, std::uint32_t c, int a = 256) const noexcept { const Pt p = P(u, v); draw::circle(cv, p.x, p.y, r * s, hex(c), a); }
    void ell(float u, float v, float rx, float ry, std::uint32_t c, float da = 0) const noexcept {
        const Pt p = P(u, v);
        draw::ellipse(cv, p.x, p.y, rx * s, ry * s, hex(c), ang() + da);
    }
    void line(float u0, float v0, float u1, float v1, float r, std::uint32_t c) const noexcept {
        const Pt a = P(u0, v0), b = P(u1, v1);
        draw::capsule(cv, a.x, a.y, b.x, b.y, std::max(r * s, 0.5f), hex(c));
    }
    void tri(float u0, float v0, float u1, float v1, float u2, float v2, std::uint32_t c) const noexcept {
        const Pt q[3] = {P(u0, v0), P(u1, v1), P(u2, v2)};
        draw::polygon(cv, q, 3, hex(c));
    }
};

// ---- the cat's treats (FISH, MILK, SHRIMP), ~22 px at s = 1; `bites` 0..3 taken (3 = done) -------------------

// A silver fish, head to the right (+u); bites come off the head end, after the last one the bones are left.
void fish(const Canvas& cv, float x, float y, float s, float ang, int bites) {
    const Ico g{cv, x, y, s, ang};
    if (bites >= 3) {  // the bones
        g.line(-8, 0, 6, 0, 0.7f, 0xF2F2F2);
        for (const float u : {-4.0f, -1.0f, 2.0f}) g.line(u, -3.5f, u, 3.5f, 0.5f, 0xF2F2F2);
        g.tri(-8, 0, -13, -4.5f, -13, 4.5f, 0xE0E6EC);
        g.disc(8, 0, 2.6f, 0xE0E6EC);
        return;
    }
    const float front = 10 - 4.5f * static_cast<float>(bites);  // the head end gets shorter
    const float mid = (front - 9) / 2, rx = (front + 9) / 2;
    g.tri(-8, 0, -14, -5.5f, -14, 5.5f, 0x4A6F94);
    g.tri(-8.5f, 0, -13, -4.2f, -13, 4.2f, 0x8FB4D8);
    g.ell(mid, 0, rx + 0.7f, 5.2f, 0x4A6F94);
    g.ell(mid, 0, rx, 4.5f, 0x8FB4D8);
    g.ell(mid, 1.8f, rx * 0.8f, 2.0f, 0xD6E6F4);
    if (bites == 0) {
        g.disc(6, -1.2f, 1.3f, 0x1E2A38);
        g.line(3.5f, -3.5f, 3.5f, 3.5f, 0.5f, 0x4A6F94);
    } else {  // a bitten edge
        for (const float v : {-2.6f, 0.0f, 2.6f}) g.disc(front, v, 1.5f, 0xF4D0C8);
    }
}

// A small blue bowl of milk, `level` 0..1 full; tipped by `ang`.
void milk(const Canvas& cv, float x, float y, float s, float ang, float level) {
    const Ico g{cv, x, y, s, ang};
    Pt q[9];
    for (int i = 0; i < 9; ++i) {
        const float a = kPi * static_cast<float>(i) / 8.0f;
        q[i] = g.P(-10 * std::cos(a), 6.5f * std::sin(a));
    }
    draw::polygon(cv, q, 9, hex(0x3E6E9E));
    for (int i = 0; i < 9; ++i) {
        const float a = kPi * static_cast<float>(i) / 8.0f;
        q[i] = g.P(-8.8f * std::cos(a), 5.4f * std::sin(a));
    }
    draw::polygon(cv, q, 9, hex(0x6FA8DC));
    g.ell(0, 0, 10, 2.6f, 0x3E6E9E);
    g.ell(0, 0.2f, 8.6f * (0.4f + 0.6f * level), 1.8f, level > 0.05f ? 0xFFFFFF : 0x2E5880);
    g.disc(-5, 3, 1.1f, 0xFFFFFF, 140);
}

// A curled pink shrimp, head at the right; bites eat the segments from the head.
void shrimp(const Canvas& cv, float x, float y, float s, float ang, int bites) {
    const Ico g{cv, x, y, s, ang};
    if (bites >= 3) {  // only the tail fan is left
        g.tri(-7, 2, -12, -1, -11, 6, 0xF07A6A);
        return;
    }
    g.tri(-7, 2, -12, -1, -11, 6, 0xF07A6A);
    constexpr float kU[5] = {-6, -3, 0.5f, 4, 7}, kV[5] = {3, 5, 5, 3, 0}, kR[5] = {2.6f, 3.2f, 3.6f, 3.8f, 3.8f};
    const int n = 5 - bites;  // segments left (5, 4, 3)
    for (int i = 0; i < n; ++i) g.disc(kU[i], kV[i] - 2, kR[i] + 0.6f, 0xC2483E);
    for (int i = 0; i < n; ++i) g.disc(kU[i], kV[i] - 2, kR[i], 0xF59482);
    for (int i = 0; i < n - 1; ++i) g.line(kU[i] + 1, kV[i] - 4.5f, kU[i] + 1, kV[i] + 0.5f, 0.4f, 0xFFFFFF);
    if (bites == 0) {
        g.disc(8, -3, 0.9f, 0x2A1A1A);
        g.line(9, -4, 14, -10, 0.35f, 0xC2483E);
        g.line(9, -3, 15, -6, 0.35f, 0xC2483E);
    }
}

void treat(const Canvas& cv, int i, float x, float y, float s, float ang, int bites) {
    if (i == 1) milk(cv, x, y, s, ang, 1.0f - static_cast<float>(std::min(bites, 3)) / 3.0f);
    else if (i == 2) shrimp(cv, x, y, s, ang, bites);
    else fish(cv, x, y, s, ang, bites);
}

// A blue pot with bamboo: `grow` 0..1, three stalks get taller and get leaves.
void bamboo(const Canvas& cv, float x, float base_y, float s, float grow, std::uint32_t t) {
    const Ico g{cv, x, base_y, s, 0};
    constexpr float kSx[3] = {-4, 0.5f, 5}, kH[3] = {22, 30, 18};
    for (int i = 0; i < 3; ++i) {
        const float h = kH[i] * (0.45f + 0.55f * grow), sw = wave(t + static_cast<std::uint32_t>(i) * 300u, 2600) * 0.8f;
        g.line(kSx[i], -10, kSx[i] + sw, -10 - h, 1.4f, 0x6DAA3E);
        for (float n = 6; n < h; n += 7) g.line(kSx[i] + sw * n / h - 1.5f, -10 - n, kSx[i] + sw * n / h + 1.5f, -10 - n, 0.5f, 0x4C8A2C);
        const float lx = kSx[i] + sw, ly = -10 - h;  // a leaf pair at the top, more as it grows
        g.ell(lx - 3.5f, ly + 1, 4, 1.4f, 0x7CC452, -0.5f);
        if (grow > 0.4f) g.ell(lx + 3.5f, ly + 3, 4, 1.4f, 0x7CC452, 0.5f);
    }
    // the pot
    const Pt pot[4] = {g.P(-9, -11), g.P(9, -11), g.P(7, 0), g.P(-7, 0)};
    draw::polygon(cv, pot, 4, hex(0x3E6E9E));
    g.line(-9.5f, -11, 9.5f, -11, 1.6f, 0x5F8FBF);
    g.line(-5, -6, 5, -6, 0.5f, 0xBFD7EE);
}

// Its little party hat on the dog's head (Sit pose at (x, y), facing left).
void dog_hat(const Canvas& cv, float x, float y, std::uint32_t t) { props::party_hat(cv, x - 2 * kDogS, y - 28 * kDogS, 12, t); }

// The dog's mouth in the Sit pose (facing left), where the bone goes.
Pt dog_mouth(float x, float y) { return {x - 13 * kDogS, y - 14 * kDogS}; }

float dog_sit_y() { return kGround - 17 * kDogS; }

// Purr: soft arcs shivering on both sides of the body.
void purr(const VisitCtx& c, std::uint32_t t) {
    const float r = 3 + 3 * wave(t, 260);
    for (const float sgn : {-1.0f, 1.0f})
        for (int i = 0; i < 2; ++i) {
            const float R = (10 + static_cast<float>(i) * 7 + r) * c.s, a = sgn > 0 ? 0.0f : kPi;
            draw::arc(c.cv, c.X(120 + sgn * 50), c.Y(164), R, a - 0.6f, a + 0.6f, 0.9f, hex(0xFFF2B8), 200 - i * 70, 4);
        }
}

void zzz(const VisitCtx& c, float hx, float hy, std::uint32_t t) {
    for (int i = 0; i < 3; ++i) {
        const float z = mdraw::ph(t + static_cast<std::uint32_t>(i) * 1000u, 3000);
        if (z > 0.85f) continue;
        draw_text(c.cv, static_cast<int>(hx + 10 + z * 14), static_cast<int>(hy - z * 30), 1 + (z > 0.3f) + (z > 0.6f), hex(0xE8E8FF), "Z");
    }
}

// ---- the actions -----------------------------------------------------------------------------------------------

// Feed: the treat flies in, the lower paw takes it, three bites (or sips), cheeks full; the dog begs on her right
// and gets a bone halfway. Too full: she pats her round belly and tosses the treat to the dog instead.
void feed(const VisitCtx& c, MascotLook& l, bool front) {
    const Reaction& r = c.in.react.r;
    const int item = std::clamp(r.item, 0, kTreatCount - 1);
    const float e = c.b.e;
    const std::uint32_t t = c.t;
    const float tsize = item == 1 ? 0.95f : 1.05f;
    // the bites: three cycles over Enjoy, each lifts the treat to the mouth, then chews
    const float cyc = e * 3, u = frac(cyc);
    const int bites = c.b.phase == Phase::Enjoy ? static_cast<int>(cyc) + (u > 0.42f) : c.b.phase == Phase::Thanks ? 3 : 0;
    // the dog: begs (sits up and bounces) until it has its bone
    const bool bone_in = c.b.phase == Phase::Thanks || (c.b.phase == Phase::Enjoy && e > 0.62f);
    const float dy = dog_sit_y() - (bone_in ? 0.0f : std::fabs(std::sin(static_cast<float>(t) / 150.0f)) * 3);
    if (!front) {
        if (r.too_full) {
            l.limbs = c.b.phase == Phase::Receive || (c.b.phase == Phase::Enjoy && e < 0.32f) ? Limbs::Hold : Limbs::Pat;
            if (c.b.phase == Phase::Enjoy && e < 0.3f) l.sway = std::sin(static_cast<float>(t) / 90.0f) * 3 * pulse(e, 0.05f, 0.28f, 0.05f);  // no, thank you
            if (c.b.phase == Phase::Thanks) l.face = Face::Happy;
        } else if (c.b.phase == Phase::Receive) {
            l.limbs = e > 0.4f ? Limbs::Hold : Limbs::Rest;
            l.head_dy = -2;
        } else if (c.b.phase == Phase::Enjoy) {
            l.limbs = Limbs::Hold;
            const float lift = pulse(u, 0.12f, 0.5f, 0.12f);
            l.head_dy = -3 * lift;
            if (u > 0.42f && item != 1) {
                l.chew = std::sin((u - 0.42f) * 9 * kPi) * 0.8f;
                l.cheeks = true;
            }
        } else if (c.b.phase == Phase::Thanks) {
            l.limbs = Limbs::Wave;
        }
        // the dog behind her, a bone once it got it (the too-full treat instead)
        draw_dog(c.cv, kDogX, dy, kDogS, -1, DogPose::Sit, t);
        const Pt m = dog_mouth(kDogX, dy);
        if (!r.too_full && bone_in) props::dog_bone(c.cv, m.x, m.y + 1, 0.5f);
        if (r.too_full && c.b.phase == Phase::Enjoy && e > 0.5f && e < 0.85f) {  // the dog chews it up
            const int dog_bites = std::min(3, static_cast<int>((e - 0.5f) / 0.1f));
            treat(c.cv, item, m.x - 2, m.y + 1, 0.55f, kPi, dog_bites);
        }
        if (r.too_full && (c.b.phase == Phase::Thanks || e > 0.85f)) props::hearts_rising(c.cv, kDogX, dy - 30 * kDogS, t + 700);
        return;
    }
    const Pt lp = mdraw::cat_low_paw(l, t);
    const Pt held{c.X(lp.x + 7), c.Y(lp.y - 6)};
    if (c.b.phase == Phase::Receive) {  // flying in, caught at the end
        const Pt at = fly(kFrom, held, smooth(e), 34);
        treat(c.cv, item, at.x, at.y, tsize, -0.6f + (1 - e) * 5, 0);
    } else if (r.too_full && c.b.phase == Phase::Enjoy && e < 0.5f) {
        if (e < 0.32f) {
            treat(c.cv, item, held.x, held.y, tsize, -0.6f, 0);
        } else {  // tossed over to the dog
            const Pt m = dog_mouth(kDogX, dy);
            const Pt at = fly(held, {m.x - 2, m.y + 1}, (e - 0.32f) / 0.18f, 26);
            treat(c.cv, item, at.x, at.y, 0.8f, -0.6f - (e - 0.32f) * 20, 0);
        }
    } else if (!r.too_full && c.b.phase == Phase::Enjoy) {
        const float tip = item == 1 ? -0.5f * pulse(u, 0.12f, 0.5f, 0.12f) : -0.6f;
        treat(c.cv, item, held.x, held.y, tsize, tip, bites);
        if (item == 1 && bites > 0) draw::ellipse(c.cv, c.X(120), c.Y(117 + l.head_dy), 4 * c.s, 1.6f * c.s, hex(0xFFFFFF));  // milk moustache
    }
    if (!r.too_full && c.b.phase == Phase::Enjoy && e > 0.5f && e <= 0.62f) {  // a bone for the dog, from the phone
        const Pt m = dog_mouth(kDogX, dy);
        const Pt at = fly(kFrom, {m.x, m.y + 1}, (e - 0.5f) / 0.12f, 80);  // high over her ears
        props::dog_bone(c.cv, at.x, at.y, 0.6f);
    }
}

// Tea time: a cup on a saucer, three slow sips; the dog naps beside her.
void coffee(const VisitCtx& c, MascotLook& l, bool front) {
    const float e = c.b.e;
    const std::uint32_t t = c.t;
    const bool welcome = c.in.react.r.welcome_back;
    const float u = frac(e * 3);
    if (!front) {
        if (c.b.phase == Phase::Receive) { l.limbs = e > 0.5f ? Limbs::Hold : Limbs::Rest; l.head_dy = -2; }
        if (c.b.phase == Phase::Enjoy) { l.limbs = Limbs::Hold; l.head_dy = -3 * pulse(u, 0.2f, 0.65f, 0.15f); }
        if (c.b.phase == Phase::Thanks) l.limbs = Limbs::Wave;
        if (welcome) {  // the dog jumps for joy too, then sits with her
            const float jump = c.b.phase <= Phase::Receive ? std::fabs(std::sin(static_cast<float>(t) / 140.0f)) * 10 : 0.0f;
            draw_dog(c.cv, kDogX, dog_sit_y() - jump, kDogS, -1, DogPose::Sit, t);
        } else {
            draw_dog(c.cv, kDogX - 2, kGround - 10 * kDogS, kDogS, -1, DogPose::Sleep, t);
        }
        return;
    }
    const Pt lp = mdraw::cat_low_paw(l, t);
    const Pt held{c.X(lp.x + 6), c.Y(lp.y - 6)};
    if (c.b.phase == Phase::Receive) {
        const Pt at = fly(kFrom, held, smooth(e), 26);
        props::tea_cup(c.cv, at.x, at.y, 0.75f, t);
    } else if (c.b.phase == Phase::Enjoy) {
        props::tea_cup(c.cv, held.x, held.y, 0.75f, t);
        if (u > 0.62f && u < 0.8f) draw::sparkle(c.cv, c.X(140), c.Y(108 + l.head_dy), 4, hex(0xFFFFFF), 200);  // aah
    }
}

// Party: hats for both of them fly in, she beckons twice as fast and hops, the dog jumps; confetti.
void party(const VisitCtx& c, MascotLook& l, bool front) {
    const float e = c.b.e;
    const std::uint32_t t = c.t;
    const float jump = c.b.phase >= Phase::Enjoy ? std::fabs(std::sin(static_cast<float>(t) / 200.0f + 1.3f)) * 12 : 0.0f;
    const float dy = dog_sit_y() - jump;
    if (!front) {
        if (c.b.phase == Phase::Enjoy || c.b.phase == Phase::Thanks) {
            l.limbs = Limbs::Wave;
            const float beat = mdraw::ph(t, 880);  // a hop on every other beat
            l.lift += beat < 0.5f ? std::sin(beat * 2 * kPi) * 7 : 0.0f;
            l.head_dy = beat >= 0.5f ? std::sin((beat - 0.5f) * 2 * kPi) * 1.5f : 0.0f;  // a nod in between
        }
        if (c.b.phase == Phase::Receive) l.head_dy = -2;
        draw_dog(c.cv, kDogX, dy, kDogS, -1, DogPose::Sit, t);
        if (c.b.phase >= Phase::Enjoy) dog_hat(c.cv, kDogX, dy, t);
        return;
    }
    const Anchors a = mascot_anchors(Mascot::Cat);
    const Pt hat{c.X(a.hat.x + l.sway), c.Y(a.hat.y + l.head_dy)};
    if (c.b.phase == Phase::Receive) {
        const Pt at = fly(kFrom, hat, smooth(e), 20);
        props::party_hat(c.cv, at.x, at.y, a.hat_w * 0.8f * c.s, t);
        const Pt at2 = fly(kFrom, {kDogX - 2 * kDogS, dy - 28 * kDogS}, smooth(std::max(0.0f, e * 1.4f - 0.4f)), 30);
        if (e > 0.28f) props::party_hat(c.cv, at2.x, at2.y, 12, t);
    } else if (c.b.phase >= Phase::Enjoy) {
        props::party_hat(c.cv, hat.x, hat.y, a.hat_w * 0.8f * c.s, t);
        props::confetti(c.cv, t);
        if (c.in.react.r.level >= 3)
            for (int i = 0; i < 4; ++i) {
                const float an = static_cast<float>(i) * kPi / 2 + static_cast<float>(t) / 400.0f;
                draw::sparkle(c.cv, c.X(120) + std::cos(an) * 64, c.Y(118) + std::sin(an) * 52,
                              3 + 3 * std::fabs(std::sin(static_cast<float>(t) / 200.0f + static_cast<float>(i))), hex(i & 1 ? 0xFFE27A : 0xFFFFFF));
            }
    }
}

// Pet: a hand comes down and strokes her head; she leans into it and purrs (a shiver, soft arcs).
void pet(const VisitCtx& c, MascotLook& l, bool front) {
    const float e = c.b.e;
    const std::uint32_t t = c.t;
    const float stroke = wave(t, 1500);  // -1..1, the hand going left and right
    if (!front) {
        if (c.b.phase == Phase::Receive || c.b.phase == Phase::Enjoy) {
            l.head_dy = 1.5f * (1 - std::fabs(stroke)) * (c.b.phase == Phase::Enjoy ? 1.0f : e);  // pressed down mid-stroke
            l.sway = std::sin(static_cast<float>(t) * 2 * kPi / 70.0f) * 0.7f + stroke * 1.5f;  // the purr tremor, leaning along
            l.face = Face::Happy;
        }
        if (c.b.phase == Phase::Thanks) l.limbs = Limbs::Wave;
        return;
    }
    if (c.b.phase == Phase::Enjoy) purr(c, t);
    // the hand: comes down over Notice and Receive, strokes over Enjoy, goes back up in Thanks
    float down = 1;
    if (c.b.phase == Phase::Notice) down = 0;
    else if (c.b.phase == Phase::Receive) down = smooth(e);
    else if (c.b.phase == Phase::Thanks) down = 1 - smooth(e * 1.6f);
    if (down <= 0) return;
    const float sx = c.b.phase == Phase::Enjoy ? stroke * 15 : 0.0f;
    const float hx = c.X(120 + sx + l.sway), hy = c.Y(70 + l.head_dy) - (1 - down) * 70;
    props::hand(c.cv, hx, hy, 0.9f, -stroke * 0.25f * (c.b.phase == Phase::Enjoy ? 1.0f : 0.0f));
}

// Play: a ball of yarn dangles down on its thread, she boxes at it with both paws; then the thread snaps, the ball
// rolls along the hill and the dog chases it, brings it back.
void play(const VisitCtx& c, MascotLook& l, bool front) {
    const float e = c.b.e;
    const std::uint32_t t = c.t;
    constexpr float kPivX = 140, kPivY = 6, kLen = 58, kBallS = 1.0f;
    // the dog's run during the second half of Enjoy: the ball goes right, comes back, the dog follows
    const bool chase = c.b.phase == Phase::Enjoy && e >= 0.55f;
    const float ce = chase ? (e - 0.55f) / 0.45f : 0.0f;
    const float ball_x = chase ? 172 + std::sin(ce * kPi * 1.5f) * 24 : 0.0f;  // 172 -> 196 -> 148 -> 172
    const float fall = chase ? smooth(ce / 0.12f) : 0.0f;
    const float bx = ball_x, by = 64 + (kGround - 8 - 64) * fall - (chase && ce > 0.12f ? std::fabs(std::sin(ce * 14)) * 6 * (1 - ce) : 0.0f);
    const float vel = std::cos(ce * kPi * 1.5f);  // which way the ball rolls
    const float dog_x = chase ? std::clamp(ball_x + (vel >= 0 ? -20.0f : 20.0f), 136.0f, 198.0f) : kDogX;
    // the swing while it dangles: away from the paw and back, the paw jabs when it comes back
    const float sw = std::sin(static_cast<float>(t) * 2 * kPi / 1200.0f);
    const float ang = 0.42f * sw;
    if (!front) {
        if (c.b.phase == Phase::Notice || c.b.phase == Phase::Receive) l.head_dy = -2;
        if (c.b.phase == Phase::Enjoy && !chase) {
            l.limbs = sw > 0.55f ? Limbs::Up : Limbs::Rest;  // a jab at the ball
            l.head_dy = -2;
            l.sway = ang * 4;
        }
        if (chase) l.sway = std::clamp((dog_x - 120) / 14, -3.0f, 3.0f);  // watches the chase
        if (c.b.phase == Phase::Thanks) l.limbs = Limbs::Wave;
        if (chase && fall >= 1) {
            draw_dog(c.cv, dog_x, kGround - 17 * kDogS, kDogS, vel >= 0 ? 1.0f : -1.0f, DogPose::Stand, t);
        } else if (c.b.phase == Phase::Thanks) {  // sits with the ball at its paws, proud
            draw_dog(c.cv, kDogX, dog_sit_y(), kDogS, -1, DogPose::Sit, t);
            props::ball(c.cv, kDogX - 14, kGround - 6, 0.7f, props::kBallYarn, 0.3f);
        } else {
            draw_dog(c.cv, kDogX, dog_sit_y(), kDogS, -1, DogPose::Sit, t);  // watches the ball
        }
        if (chase) {
            if (fall < 1) draw::capsule(c.cv, bx, by - 8, bx + 4, by - 26 - 10 * (1 - fall), 0.6f, hex(0xE0607A));  // the snapped thread
            props::ball(c.cv, bx, by, kBallS, props::kBallYarn, ce * 30);
        }
        return;
    }
    if (c.b.phase == Phase::Receive || (c.b.phase == Phase::Enjoy && !chase)) {
        const float len = c.b.phase == Phase::Receive ? kLen * smooth(e) : kLen;
        const float a = c.b.phase == Phase::Receive ? 0.0f : ang;
        const float x = kPivX + std::sin(a) * len, y = kPivY + std::cos(a) * len;
        draw::capsule(c.cv, kPivX, kPivY - 10, x, y, 0.6f, hex(0xE0607A));
        props::ball(c.cv, x, y, kBallS, props::kBallYarn, a * 2);
        if (l.limbs == Limbs::Up && sw > 0.9f) draw::sparkle(c.cv, x + 6, y + 6, 4, hex(0xFFF7B0));  // bop
    }
}

// Water: a small can in the lower paw, three pours on a pot of bamboo, which grows.
void water(const VisitCtx& c, MascotLook& l, bool front) {
    const float e = c.b.e;
    const std::uint32_t t = c.t;
    const float u = frac(e * 3);
    const float grow = c.b.phase == Phase::Enjoy ? (std::floor(e * 3) + smooth((u - 0.4f) / 0.4f)) / 3 : c.b.phase == Phase::Thanks ? 1.0f : 0.0f;
    const float pot_x = 70, pot_y = 168;
    if (!front) {
        if (c.b.phase == Phase::Receive) { l.limbs = e > 0.5f ? Limbs::Hold : Limbs::Rest; l.head_dy = -2; }
        if (c.b.phase == Phase::Enjoy) { l.limbs = Limbs::Hold; l.sway = -1.5f; l.head_dy = 1; }
        if (c.b.phase == Phase::Thanks) l.limbs = Limbs::Wave;
        bamboo(c.cv, pot_x, pot_y, 1.15f, grow, t);
        if (c.b.phase == Phase::Thanks) props::watering_can(c.cv, pot_x + 20, pot_y - 6, 0.7f, 0, t);  // set down beside the pot
        return;
    }
    const Pt lp = mdraw::cat_low_paw(l, t);
    const Pt held{c.X(lp.x - 13), c.Y(lp.y - 4)};
    if (c.b.phase == Phase::Receive) {
        const Pt at = fly(kFrom, held, smooth(e), 22);
        props::watering_can(c.cv, at.x, at.y, 0.8f, 0, t);
    } else if (c.b.phase == Phase::Enjoy) {
        const float tilt = pulse(u, 0.08f, 0.6f, 0.1f);
        props::watering_can(c.cv, held.x, held.y, 0.8f, tilt, t);
        if (u > 0.55f && u < 0.75f) draw::sparkle(c.cv, pot_x + 6, pot_y - 36 - grow * 14, 4, hex(0xFFF7B0));
    }
}

// Good night (or a nap): a nightcap floats down, she yawns, her raised paw sinks, she nods off; the dog curls up.
void goodnight(const VisitCtx& c, MascotLook& l, bool front) {
    const float e = c.b.e;
    const std::uint32_t t = c.t;
    const float k = std::clamp(c.in.react.k, 0.0f, 1.0f);
    if (!front) {
        if (c.b.phase == Phase::Notice) l.chew = std::sin(kPi * e);  // a big yawn
        if (c.b.phase == Phase::Receive) { l.face = Face::Half; l.head_dy = -1; }
        if (c.b.phase >= Phase::Enjoy) {
            const float sink = smooth((k - kReceiveEnd) / 0.08f);
            l.face = Face::Asleep;
            l.limbs = Limbs::Rest;
            l.head_dy = 3.6f * sink + 0.5f * wave(t, 3000) * sink;  // the paw sinks with the head, breathing
        }
        if (c.b.phase <= Phase::Receive) draw_dog(c.cv, kDogX, dog_sit_y(), kDogS, -1, DogPose::Sit, t);
        else draw_dog(c.cv, kDogX - 2, kGround - 10 * kDogS, kDogS, -1, DogPose::Sleep, t);
        return;
    }
    const Anchors a = mascot_anchors(Mascot::Cat);
    const Pt cap{c.X(a.hat.x + l.sway), c.Y(a.hat.y + 1 + l.head_dy)};
    if (c.b.phase == Phase::Receive) {
        const Pt at = fly(kFrom, cap, smooth(e), 16);
        props::nightcap(c.cv, at.x, at.y, a.hat_w * 0.78f * c.s);
    } else if (c.b.phase >= Phase::Enjoy) {
        props::nightcap(c.cv, cap.x, cap.y, a.hat_w * 0.78f * c.s);
        if (k > kReceiveEnd + 0.06f) zzz(c, c.X(150), c.Y(80), t);
    }
}

// Gift: it flies into the raised paw; she admires it, holds it up high, keeps it.
void gift(const VisitCtx& c, MascotLook& l, bool front) {
    const float e = c.b.e;
    const std::uint32_t t = c.t;
    const bool high = c.b.phase == Phase::Enjoy && e > 0.45f && e < 0.85f;
    if (!front) {
        if (c.b.phase == Phase::Receive) l.head_dy = -2;
        if (c.b.phase == Phase::Enjoy) {
            l.sway = 2.5f * pulse(e, 0.0f, 0.45f, 0.1f);  // leans to look at it
            l.head_dy = -1.5f * pulse(e, 0.0f, 0.45f, 0.1f);
            l.face = e < 0.45f ? Face::Open : Face::Happy;
            if (high) l.limbs = Limbs::Up;
        }
        return;
    }
    const Pt hp = mdraw::cat_high_paw(l, t);
    const Pt on{c.X(hp.x), c.Y(hp.y - 17)};
    const int i = std::clamp(c.in.react.r.item, 0, kGiftCount - 1);
    if (c.b.phase == Phase::Receive) {
        const Pt at = fly(kFrom, on, smooth(e), 40);
        props::gift_icon(c.cv, at.x, at.y, 1.9f, i);
    } else if (c.b.phase >= Phase::Enjoy) {
        props::gift_icon(c.cv, on.x, on.y, 1.9f, i);
        if (high || (c.in.react.r.new_gift && c.b.phase == Phase::Enjoy))
            draw::sparkle(c.cv, on.x + 10, on.y - 8, 3 + 3 * std::fabs(wave(t, 700)), hex(0xFFF7B0));
    }
}

}  // namespace

void visit_cat(const VisitCtx& ctx, MascotLook& look, bool front) noexcept {
    const Reaction& r = ctx.in.react.r;
    if (!front) {  // shared: looks up on Notice; a welcome back or a new level is cheered with both paws, hopping
        look.wave = false;
        look.lift = kSeat;
        if (ctx.b.phase == Phase::Notice) {
            look.head_dy = -2 * smooth(ctx.b.e * 2);
            if (r.welcome_back || r.level_up) {
                look.limbs = Limbs::Up;
                look.lift += std::fabs(std::sin(kPi * ctx.b.e * 3)) * 8;
            }
        }
        if (ctx.b.phase == Phase::Thanks) look.limbs = Limbs::Wave;  // waves back (the actions may change it)
    }
    switch (r.action) {
        case Action::Feed: feed(ctx, look, front); break;
        case Action::Coffee: coffee(ctx, look, front); break;
        case Action::Party: party(ctx, look, front); break;
        case Action::Pet: pet(ctx, look, front); break;
        case Action::Play: play(ctx, look, front); break;
        case Action::Water: water(ctx, look, front); break;
        case Action::GoodNight: goodnight(ctx, look, front); break;
        case Action::Gift: gift(ctx, look, front); break;
    }
}

}  // namespace screen
