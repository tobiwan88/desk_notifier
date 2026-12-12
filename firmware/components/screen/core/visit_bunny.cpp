// screen: the bunny's visit, see visit_view.hpp. Pure C++.
//
// What the bunny does (design units of mascot_bunny.cpp; things from the owner fly in from the top left):
//   Feed      a carrot / clover / strawberry lands in its paws; three bites, each with a dip of the head, chewing
//             with full cheeks in between (the carrot slides up through the paws and gets shorter, the clover loses a
//             leaf, the strawberry gets bitten); then it is gone and the bunny waves.
//   too full  it shakes its head, the treat drops on the grass, a round belly that it pats.
//   Coffee    a glass of carrot juice with a straw, sipped empty; the empty glass stands on the grass.
//   Party     a party hat lands between the ears, then hops with the paws up, squashed on landing, confetti.
//   Pet       a hand comes down and strokes between the ears; the head leans into it, ears laid back, nose wiggles.
//   Play      a tennis ball bounces in and rolls back and forth; the bunny jumps over it (binky: a twist in the air).
//   Water     with a watering can in its paws it leans over a carrot bed on the left; the sprouts grow.
//   GoodNight a nightcap lands over the right ear; it falls asleep, the head sinks, ears droop, Zzz.
//   Gift      the gift lands in its paws; it looks at it, then shows it proudly (ears up, a little wiggle).
//   Thanks    (all but GoodNight) it waves with the right paw.
#include "screen/core/visit_view.hpp"

#include <algorithm>
#include <cmath>

#include "screen/core/draw.hpp"
#include "screen/core/mascot_draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/props.hpp"

namespace screen {
namespace {

using draw::hex;
using draw::Pt;
using mdraw::kDeg;
using mdraw::kPi;
using mdraw::P;

float smooth(float k) noexcept { k = std::clamp(k, 0.0f, 1.0f); return k * k * (3 - 2 * k); }
float pulse(float k, float a, float b, float e) noexcept { return std::min(smooth((k - a) / e), smooth((b - k) / e)); }
float frac(float v) noexcept { return v - std::floor(v); }
float wave(std::uint32_t t, std::uint32_t period) noexcept { return mdraw::wave(t, period); }

// the offsets mascot_bunny.cpp applies for the pose: body/paws (0.4 sway, 0.4 head_dy), head (sway, head_dy)
struct Off { float bx, py, hx, hy; };
Off off_of(const MascotLook& l) noexcept { return {l.sway * 0.4f, l.head_dy * 0.4f, l.sway, l.head_dy}; }

// where a thing from the owner is on its way from the top left (off the round screen) to the design point (x, y)
struct Flight { float x, y, spin; };
Flight fly(const VisitCtx& c, float u, float x, float y) noexcept {
    const float sx = (14 - c.cx) / c.s + 120, sy = (46 - c.cy) / c.s + 120;  // the screen point (14, 46)
    const float e = smooth(u);
    return {sx + (x - sx) * e, sy + (y - sy) * e - std::sin(kPi * e) * 22, (1 - e) * 6};
}

// Every colour here has blue >= 0x48 (9 of 31 in RGB565): no blend of them with each other, the white bunny or the
// sky can come out as the squirrel's fur (blue 5 and 7), which test_visit_view checks for.
constexpr std::uint32_t kOrange = 0xF58A4C, kOrangeDark = 0xA04448, kLeaf = 0x5BAA4C, kLeafDark = 0x2F7A48;

// a carrot from its tip (tx, ty) towards the green top, direction `deg` (0 = right, 90 = down), `len` long
void carrot(const P& p, float tx, float ty, float deg, float len) {
    const float a = deg * kDeg, dx = std::cos(a), dy = std::sin(a), nx = -dy, ny = dx;
    const float bx = tx + dx * len, by = ty + dy * len, w = 6.2f, g = 1.4f;
    for (int i = -1; i <= 1; ++i) {
        const float la = a + static_cast<float>(i) * 0.5f;
        p.line(bx, by, bx + std::cos(la) * 11, by + std::sin(la) * 11, 2.2f, i ? kLeaf : kLeafDark);
    }
    const Pt o[3] = {{tx - dx * g, ty - dy * g}, {bx + nx * (w + g), by + ny * (w + g)}, {bx - nx * (w + g), by - ny * (w + g)}};
    p.poly(o, 3, kOrangeDark);
    p.circle(bx, by, w + g, kOrangeDark);
    const Pt f[3] = {{tx, ty}, {bx + nx * w, by + ny * w}, {bx - nx * w, by - ny * w}};
    p.poly(f, 3, kOrange);
    p.circle(bx, by, w, kOrange);
    for (const float q : {0.45f, 0.72f}) {  // the rings of a carrot
        const float rx = tx + dx * len * q, ry = ty + dy * len * q, hw = w * q;
        p.line(rx - nx * hw * 0.7f, ry - ny * hw * 0.7f, rx + nx * hw * 0.1f, ry + ny * hw * 0.1f, 0.7f, kOrangeDark);
    }
}

// a clover: the stem from (x, y) up to the right, `leaves` 0..3 heart-shaped leaves at the top
void clover(const P& p, float x, float y, float spin, int leaves) {
    const float a = (-66 + spin * 57) * kDeg, tx = x + std::cos(a) * 19, ty = y + std::sin(a) * 19;
    p.line(x, y, tx, ty, 1.5f, kLeafDark);
    for (int i = 0; i < leaves; ++i) {
        const float la = a + (static_cast<float>(i) - 1) * 2.1f;
        p.oellipse(tx + std::cos(la) * 5.8f, ty + std::sin(la) * 5.8f, 4.8f, 6.0f, 0x6CC04C, kLeafDark, la / kDeg + 90);
    }
}

// a strawberry centred at (x, y), `bites` 0..2 taken out of its top
void strawberry(const P& p, float x, float y, float spin, int bites) {
    const float r = bites >= 2 ? 7.0f : 8.2f;
    const Pt out[3] = {{x - r * 1.05f, y + 1}, {x + r * 1.05f, y + 1}, {x + spin, y + r * 1.75f}};
    const Pt tip[3] = {{x - r * 0.95f, y + 1}, {x + r * 0.95f, y + 1}, {x + spin, y + r * 1.6f}};
    p.poly(out, 3, 0x9A1E48);
    p.circle(x, y, r + 1.2f, 0x9A1E48);
    p.poly(tip, 3, 0xE23A4C);
    p.circle(x, y, r, 0xE23A4C);
    for (int i = 0; i < 5; ++i) p.circle(x - 3.6f + static_cast<float>(i % 3) * 3.6f, y + 1 + static_cast<float>(i / 3) * 4.6f, 0.9f, 0xFFE27A);
    for (int i = -1; i <= 1; ++i) p.ellipse(x + static_cast<float>(i) * 3.4f, y - r + 0.6f, 3.0f, 1.6f, kLeaf, static_cast<float>(i) * 30);
    if (bites >= 1) p.circle(x + 5, y - r + 2.0f, 4.0f, 0xFBFAF7);  // the bunny's white fur shows through the bites
    if (bites >= 2) p.circle(x - 3, y - r + 0.8f, 3.4f, 0xFBFAF7);
}

// the treat `i` (0 carrot, 1 clover, 2 strawberry) held at the paws (x, y), `bites` 0..3 taken (3 = gone)
void treat(const P& p, int i, float x, float y, float spin, int bites) {
    if (bites >= 3) return;
    switch (i) {
        case 1: clover(p, x - 4, y + 12, spin, 3 - bites); break;
        case 2: strawberry(p, x, y - 3, spin, bites); break;
        default: {  // tip up at the mouth; the carrot slides up through the paws as it gets shorter
            const float len = 36.0f - 10.0f * static_cast<float>(bites);
            carrot(p, x + 4, y - 11, 116 + spin * 50, len);
            break;
        }
    }
}

// a glass of carrot juice, middle (x, y), 24 tall; `level` 0..1 how full, a straw up to the right (its top at
// (x + 5, y - 18), the mouth when held in the paws)
void juice(const P& p, float x, float y, float level, float tilt, std::uint32_t t) {
    const float sx = x + tilt, top = y - 12, bot = y + 12;
    p.line(x + 1, y + 3, sx + 5, top - 6, 1.6f, 0xD9584A);  // the straw, red with a white ring
    p.line(sx + 3.6f, top - 2.4f, sx + 4.2f, top - 4, 1.5f, 0xFFFFFF);
    const Pt out[4] = {{sx - 9.3f, top - 1}, {sx + 9.3f, top - 1}, {x + 7.6f, bot + 1}, {x - 7.6f, bot + 1}};
    p.poly(out, 4, 0x8FA8BC);
    const Pt glass[4] = {{sx - 8.3f, top}, {sx + 8.3f, top}, {x + 6.6f, bot}, {x - 6.6f, bot}};
    p.poly(glass, 4, 0xEEF8FF);
    if (level > 0.02f) {
        const float yl = bot - 1 - 21 * level, hw = 6 + 2 * (bot - yl) / 24, lean = tilt * (1 - level);
        const Pt j[4] = {{x - hw + lean, yl}, {x + hw + lean, yl}, {x + 6, bot - 1}, {x - 6, bot - 1}};
        p.poly(j, 4, 0xF7964C);
        const float b = mdraw::ph(t, 700);  // a bubble rising along the straw
        if (level > 0.15f) p.circle(x + 2, bot - 3 - (bot - yl - 4) * b, 1.2f, 0xFFD39A, static_cast<int>(220 * (1 - b)));
    }
    p.circle(sx - 8, top + 0.5f, 4.0f, kOrangeDark);  // a carrot slice on the rim
    p.circle(sx - 8, top + 0.5f, 3.0f, kOrange);
    p.line(sx - 5, top + 4, x - 4.4f, bot - 4, 0.9f, 0xFFFFFF, 200);  // shine
}

// the carrot bed on the left: soil darkening as it gets wet, three sprouts growing with `grow` 0..1
void carrot_bed(const P& p, float grow, float wet, std::uint32_t t) {
    p.ellipse(56, 195, 25, 6.5f, 0x7A524A);
    p.ellipse(56, 194, 21, 4.5f, 0x4E3348, 0, static_cast<int>(200 * wet));
    for (int i = 0; i < 3; ++i) {
        const float x = 44 + 12 * static_cast<float>(i), g = smooth(grow * 1.4f - static_cast<float>(i) * 0.2f);
        const float h = 2.5f + 11 * g, sway = 1.2f * wave(t + static_cast<std::uint32_t>(i) * 400u, 2200);
        if (g > 0.6f) p.dome(x, 194, 3.4f, 3.4f * smooth((g - 0.6f) / 0.4f) + 0.1f, kOrange);
        for (int j = -1; j <= 1; ++j)
            p.line(x, 193, x + static_cast<float>(j) * (1.5f + 2 * g) + sway, 193 - h * (j ? 0.8f : 1.0f), 1.0f, j ? kLeaf : kLeafDark);
    }
}

// the white paws of mascot_bunny.cpp, again over something that was drawn on the bunny
void paw(const P& p, float x, float y, float deg = 0) { p.oellipse(x, y, 7, 8, 0xFBFAF7, 0xC9D3CC, deg); }

// the front of both Limbs::Hold paws again, over the thing they hold
void fingers(const P& p, const Off& o) {
    p.oellipse(111 + o.bx, 144 + o.py, 5, 5.5f, 0xFBFAF7, 0xC9D3CC, -18);
    p.oellipse(129 + o.bx, 144 + o.py, 5, 5.5f, 0xFBFAF7, 0xC9D3CC, 18);
}

void zzz(const VisitCtx& c, float x, float y, std::uint32_t t) {
    for (int i = 0; i < 3; ++i) {
        const float z = mdraw::ph(t + static_cast<std::uint32_t>(i) * 1000u, 3000);
        if (z > 0.85f) continue;
        draw_text(c.cv, static_cast<int>(c.X(x) + z * 12), static_cast<int>(c.Y(y) - z * 30), 1 + (z > 0.3f) + (z > 0.6f), hex(0xE8E8FF), "Z");
    }
}

// the hop of the party and the play: lift in the air, squash (head_dy) on landing; q 0..1 through one hop
void hop(float q, float height, MascotLook& l) {
    if (q < 0.72f) l.lift = height * std::sin(kPi * q / 0.72f);
    else l.head_dy = 7 * std::sin(kPi * (q - 0.72f) / 0.28f);  // 33 -> 29.5, about 0.9
}

// ---- the pose (front = false) ------------------------------------------------------------------------------------

void pose(const VisitCtx& c, MascotLook& l) {
    const Reaction& r = c.in.react.r;
    const Beat b = c.b;
    const std::uint32_t t = c.t;
    const bool holds = r.action == Action::Coffee || r.action == Action::Water || r.action == Action::Gift ||
                       (r.action == Action::Feed && !r.too_full);
    if (b.phase == Phase::Notice) {  // looks up, ears perk
        l.head_dy = -3 * smooth(b.e * 2.5f);
        return;
    }
    if (b.phase == Phase::Receive) {  // follows the thing coming in from the left, paws up to take it
        l.head_dy = -3 * (1 - smooth(b.e));
        l.sway = -3 * (1 - smooth(b.e));
        if (holds && b.e > 0.55f) l.limbs = Limbs::Hold;
        if (r.action == Action::Feed && r.too_full && b.e > 0.4f) l.sway = 3.5f * wave(t, 360) * pulse(b.e, 0.4f, 1.0f, 0.1f);  // no, thanks
        if (r.action == Action::Party && b.e > 0.8f) l.limbs = Limbs::Up;
        if (r.action == Action::Pet) l.head_dy = 3 * smooth((b.e - 0.6f) / 0.4f);
        return;
    }
    if (b.phase == Phase::Thanks) {
        if (r.action == Action::GoodNight) { l.head_dy = 5 + 0.8f * wave(t, 3000); return; }
        l.limbs = Limbs::Wave;
        if (r.action == Action::Pet) l.head_dy = 4 * (1 - smooth(b.e * 3));
        return;
    }
    // Enjoy
    const float e = b.e;
    switch (r.action) {
        case Action::Feed: {
            if (r.too_full) { l.limbs = Limbs::Pat; l.head_dy = 1; break; }
            l.limbs = Limbs::Hold;
            const float q = frac(e * 3);  // three bites: dip to the treat, bite, chew
            l.head_dy = 3 * pulse(q, 0.22f, 0.5f, 0.1f);
            const bool chewing = q > 0.45f || e * 3 >= 2.45f;
            if (chewing) { l.chew = std::sin(static_cast<float>(t) * (2 * kPi / 260.0f)); l.cheeks = true; }
            break;
        }
        case Action::Coffee: {
            l.limbs = Limbs::Hold;
            const float q = frac(e * 3);
            l.head_dy = 2 * pulse(q, 0.15f, 0.65f, 0.1f);  // a sip through the straw
            break;
        }
        case Action::Party: {
            const std::uint32_t period = r.level >= 3 ? 700u : 820u;
            const float q = mdraw::ph(t, period);
            l.limbs = Limbs::Up;
            hop(q, 16, l);
            if (q < 0.72f) l.sway = ((t / period) & 1u ? 3.0f : -3.0f) * std::sin(kPi * q / 0.72f);
            break;
        }
        case Action::Pet: {
            const float s = std::sin(static_cast<float>(t) * (2 * kPi / 1600.0f));
            l.head_dy = 4.5f + s;  // leans into the hand, ears laid back
            l.sway = 1.5f * std::sin(static_cast<float>(t) * (2 * kPi / 3200.0f));
            l.chew = 0.6f * std::sin(static_cast<float>(t) * (2 * kPi / 200.0f));  // the nose wiggles
            break;
        }
        case Action::Play: {
            const float q = frac(e * 3), dir = static_cast<int>(e * 3) % 2 ? -1.0f : 1.0f;
            const float x = dir > 0 ? 40 + 160 * q : 200 - 160 * q;  // the ball
            const float j = (dir > 0 ? x - 72 : 168 - x) / 96;      // 0..1 while the ball passes under it
            if (j > -0.14f && j < 0) l.head_dy = 4 * std::sin(kPi * -j / 0.14f);  // crouch
            else if (j >= 0 && j <= 1) {
                l.lift = 25 * std::sin(kPi * j);
                l.sway = dir * 6 * std::sin(2 * kPi * j);  // the binky twist
                l.limbs = Limbs::Up;
            } else if (j > 1 && j < 1.16f) l.head_dy = 7 * std::sin(kPi * (j - 1) / 0.16f);
            break;
        }
        case Action::Water:
            l.limbs = Limbs::Hold;
            l.sway = -4;  // leans over the bed
            l.head_dy = 1.5f * pulse(frac(e * 3), 0.15f, 0.75f, 0.12f);
            break;
        case Action::GoodNight:
            l.head_dy = 5.5f * smooth(e * 4) + 0.8f * wave(t, 3000);  // sinks into sleep, ears droop
            break;
        case Action::Gift:
            l.limbs = Limbs::Hold;
            if (e < 0.3f) l.head_dy = 2;  // looks at it
            else {
                l.head_dy = -3 * smooth((e - 0.3f) / 0.15f);  // proud, ears up
                l.sway = 2 * std::sin(static_cast<float>(t) * (2 * kPi / 1400.0f)) * smooth((e - 0.3f) / 0.15f);
            }
            break;
    }
}

// what is behind the bunny
void back(const VisitCtx& c) {
    const Reaction& r = c.in.react.r;
    const Beat b = c.b;
    const P p{c.cv, c.cx, c.cy, c.s};
    if (r.action == Action::Water) {
        const float grow = b.phase == Phase::Enjoy ? b.e : b.phase == Phase::Thanks ? 1.0f : 0.0f;
        carrot_bed(p, grow, std::min(1.0f, grow * 2), c.t);
    }
    if (r.action == Action::Play) {  // the ball, behind the bunny when it passes under it
        float x = 40, y = 186, ang = 0;
        if (b.phase == Phase::Receive) {
            if (b.e < 0.7f) { const Flight f = fly(c, b.e / 0.7f, 40, 186); x = f.x; y = f.y; ang = f.spin; }
            else y = 186 - 14 * std::sin(kPi * (b.e - 0.7f) / 0.3f);  // one more bounce
        } else if (b.phase == Phase::Enjoy) {
            const float q = frac(b.e * 3);
            const bool right = static_cast<int>(b.e * 3) % 2 == 0;
            x = right ? 40 + 160 * q : 200 - 160 * q;
            ang = x / 10;
        } else if (b.phase == Phase::Thanks) {
            x = 200; ang = 20;
        }
        if (b.phase != Phase::Notice) props::ball(c.cv, c.X(x), c.Y(y), 0.95f, props::kBallTennis, ang);
    }
}

// ---- what the bunny holds and wears (front = true) ---------------------------------------------------------------

void front_props(const VisitCtx& c, const MascotLook& l) {
    const Reaction& r = c.in.react.r;
    const Beat b = c.b;
    const std::uint32_t t = c.t;
    const P p{c.cv, c.cx, c.cy, c.s};
    const Off o = off_of(l);
    const Anchors a = mascot_anchors(Mascot::Bunny);
    const float hx = a.hold.x + o.bx, hy = a.hold.y + o.py;  // between the paws
    const float u = b.phase == Phase::Receive ? std::min(1.0f, b.e / 0.8f) : 1.0f;  // the flight, caught at 0.8
    const bool flying = b.phase == Phase::Receive && u < 1;
    const bool before = b.phase == Phase::Notice;
    switch (r.action) {
        case Action::Feed: {
            if (before) break;
            if (r.too_full) {
                if (b.phase == Phase::Receive && b.e < 0.6f) {
                    const Flight f = fly(c, b.e / 0.6f, 96, 146);
                    treat(p, r.item, f.x, f.y, f.spin, 0);
                } else {  // dropped on the grass
                    const float d = b.phase == Phase::Receive ? smooth((b.e - 0.6f) / 0.4f) : 1.0f;
                    treat(p, r.item, 96 - 22 * d, 146 + 40 * d * d, 1.2f * d, 0);
                }
                if (b.phase == Phase::Enjoy || b.phase == Phase::Thanks) {  // the round belly, the paws over it
                    p.oellipse(120 + o.bx, 164 + o.py, 33, 26, 0xFFF1F0, 0xD9CACC);
                    p.arc(120 + o.bx, 163 + o.py, 22, kPi * 1.15f, kPi * 1.4f, 1.2f, 0xFFFFFF);
                    p.circle(109 + o.bx, 153 + o.py, 3, 0xFFFFFF);
                    paw(p, 108 + o.bx, 168 + o.py);
                    if (l.limbs == Limbs::Pat) paw(p, 134 + o.bx, 154 + o.py - std::fabs(mdraw::wave(t, 900)) * 6, 25);
                    else paw(p, 132 + o.bx, 168 + o.py);
                }
                break;
            }
            if (b.phase == Phase::Thanks) break;  // eaten
            if (flying) {
                const Flight f = fly(c, u, hx, hy);
                treat(p, r.item, f.x, f.y, f.spin, 0);
                break;
            }
            const int bites = b.phase == Phase::Enjoy ? std::min(3, static_cast<int>(b.e * 3) + (frac(b.e * 3) > 0.42f)) : 0;
            treat(p, r.item, hx, hy, 0, bites);
            if (bites < 3) {  // the paws hold it
                fingers(p, o);
            }
            break;
        }
        case Action::Coffee: {
            if (before) break;
            if (b.phase == Phase::Thanks) { juice(p, 80, 184, 0, 0, t); break; }  // the empty glass on the grass
            if (flying) {
                const Flight f = fly(c, u, hx, hy + 3);
                juice(p, f.x, f.y, 1, std::sin(f.spin) * 4, t);
                break;
            }
            const float level = b.phase == Phase::Enjoy ? 1 - 0.95f * b.e : 1.0f;
            juice(p, hx, hy + 3, level, 0, t);
            fingers(p, o);
            break;
        }
        case Action::Party: {
            props::confetti(c.cv, t);
            if (before) break;
            const float w = 30 * c.s;
            if (flying) {
                const Flight f = fly(c, u, a.hat.x + o.hx, a.hat.y + o.hy);
                props::party_hat(c.cv, c.X(f.x), c.Y(f.y), w, t);
                break;
            }
            props::party_hat(c.cv, c.X(a.hat.x + o.hx), c.Y(a.hat.y + o.hy + 1), w, t);
            if (r.level >= 3) {
                for (int i = 0; i < 4; ++i) {
                    const float an = static_cast<float>(i) * kPi / 2 + static_cast<float>(t) / 400.0f;
                    const float tw = std::fabs(std::sin(static_cast<float>(t) / 200.0f + static_cast<float>(i)));
                    draw::sparkle(c.cv, c.X(120) + std::cos(an) * 60, c.Y(104) + std::sin(an) * 50, 3 + 3 * tw, hex(i & 1 ? 0xFFE27A : 0xFFFFFF));
                }
            }
            break;
        }
        case Action::Pet: {
            if (before) break;
            const float top = a.hat.y + o.hy - 2;  // fingertips between the ears
            float y = top, x = a.hat.x + o.hx;
            if (b.phase == Phase::Receive) y = -40 + (top + 40) * smooth(b.e / 0.85f);
            else if (b.phase == Phase::Enjoy) {
                const float s = static_cast<float>(t) * (2 * kPi / 1600.0f);
                y = top - 3 + 3 * std::sin(s);
                x += 3 * std::sin(2 * s);
            } else y = top - (top + 60) * smooth(b.e * 1.6f);  // and away
            props::hand(c.cv, c.X(x), c.Y(y), 0.85f, 0);
            if (b.phase == Phase::Enjoy) {
                props::hearts_rising(c.cv, c.X(76), c.Y(104), t);
            }
            break;
        }
        case Action::Play:
            if (b.phase == Phase::Enjoy && l.lift > 22) draw::sparkle(c.cv, c.X(120), c.Y(194), 4, hex(0xFFF7B0));
            break;
        case Action::Water: {
            if (before) break;
            if (b.phase == Phase::Thanks) { props::watering_can(c.cv, c.X(170), c.Y(184), 1.15f, 0, t); break; }
            const float cx = 95 + o.bx, cy = 150 + o.py;  // the handle in the left paw, the spout over the bed
            if (flying) {
                const Flight f = fly(c, u, cx, cy);
                props::watering_can(c.cv, c.X(f.x), c.Y(f.y), 1.15f, 0, t);
                break;
            }
            const float tilt = b.phase == Phase::Enjoy ? pulse(frac(b.e * 3), 0.15f, 0.75f, 0.12f) : 0.0f;
            props::watering_can(c.cv, c.X(cx), c.Y(cy), 1.15f, tilt, t);
            paw(p, 110.5f + o.bx, 142 + o.py, -18);
            break;
        }
        case Action::GoodNight: {
            if (before) break;
            const float w = 30 * c.s;
            const float x = 130 + o.hx, y = 80 + o.hy;  // over the right ear
            if (flying) {
                const Flight f = fly(c, u, x, y);
                props::nightcap(c.cv, c.X(f.x), c.Y(f.y), w);
                break;
            }
            props::nightcap(c.cv, c.X(x), c.Y(y), w);
            if (b.phase != Phase::Receive) zzz(c, 172, 98, t);
            break;
        }
        case Action::Gift: {
            if (before) break;
            if (b.phase == Phase::Thanks) {  // kept in the left paw while the right one waves
                props::gift_icon(c.cv, c.X(110 + o.bx), c.Y(156 + o.py), 2.0f, r.item);
                break;
            }
            if (flying) {
                const Flight f = fly(c, u, hx, hy);
                props::gift_icon(c.cv, c.X(f.x), c.Y(f.y), 2.0f, r.item);
                break;
            }
            props::gift_icon(c.cv, c.X(hx), c.Y(hy - 3), 2.0f, r.item);
            fingers(p, o);
            if (b.phase == Phase::Enjoy && b.e > 0.3f) {
                const float tw = std::fabs(std::sin(static_cast<float>(t) / 160.0f));
                draw::sparkle(c.cv, c.X(hx + 12), c.Y(hy - 10), 3 + 3 * tw, hex(0xFFF7B0));
                draw::sparkle(c.cv, c.X(hx - 13), c.Y(hy - 2), 2 + 2 * (1 - tw), hex(0xFFFFFF));
            }
            break;
        }
    }
}

}  // namespace

void visit_bunny(const VisitCtx& ctx, MascotLook& look, bool front) noexcept {
    if (!front) {
        pose(ctx, look);
        back(ctx);
    } else {
        front_props(ctx, look);
    }
}

}  // namespace screen
