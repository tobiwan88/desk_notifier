// screen: drawing the lucky cat and her small black dog. Pure C++.
#include "screen/core/mascot_draw.hpp"

namespace screen::mdraw {

// ---- the lucky cat: sitting, collar with a bell, one paw raised (it beckons when `wave`) ----------------------
//
// The visit pose (MascotLook): the raised paw is her trademark and stays up in every Limbs state except Up (higher)
// and Wave (a fast, wide beckon). The lower paw does the work: Hold brings it up to the chest (`hold` anchor) and,
// while the head is raised (head_dy < 0), on up to the mouth (a bite, a sip); Up raises it too (both paws up,
// cheering or boxing at a toy); Pat pats a round, full belly. The raised paw sinks to rest on the body while she
// sleeps: Face::Asleep with the head lowered (head_dy > 0, all the way at 3). head_dy and sway move the head,
// sway half as much the body; chew opens the mouth, cheeks puffs them out. All zero = the normal drawing.

namespace {

struct CatInk {
    std::uint32_t base, ol, inner, ink, soft, ear_l, ear_r;
};

CatInk cat_ink(Coat c) {
    if (c == Coat::Gold) return {0xEAB83E, 0xA57A1E, 0xF7D57A, 0x5E3B12, 0xA57A1E, 0xEAB83E, 0xEAB83E};
    if (c == Coat::Black) return {0x2D2B36, 0x1E1C24, 0xC97A8A, 0xC9C2D6, 0xC9C2D6, 0x2D2B36, 0x2D2B36};
    return {0xFFFDF8, 0x5A4A44, 0xF4A9A8, 0x3A2E2A, 0x5A4A44, 0xE8954A, 0x3A3438};
}

// how far the raised paw has sunk (0 = up, 1 = resting on the body)
float paw_drop(const MascotLook& l) { return l.limbs == Limbs::Rest && l.face == Face::Asleep ? std::clamp(l.head_dy / 3.0f, 0.0f, 1.0f) : 0.0f; }

struct HighPaw {
    float bx, py, sw, ax, ay, ary, ang;  // the paw at (bx + sw, py), the arm (ellipse centre, long radius, angle in deg)
    float px() const { return bx + sw; }
};

HighPaw high_paw(const MascotLook& l, std::uint32_t t) {
    float sw = 0;
    if (l.limbs == Limbs::Wave) sw = wave(t, 600) * 8.0f;
    else if (l.wave) sw = wave(t, 1200) * 5.0f;
    HighPaw h{170, 96, sw, 160 + sw * 0.4f, 126, 22, 20 + sw};
    if (l.limbs == Limbs::Up) h = {172, 78, sw, 163 + sw * 0.4f, 114, 26, 12 + sw};
    const float d = paw_drop(l);
    if (d > 0) {
        h.bx += (150 - h.px()) * d; h.py += (166 - h.py) * d;
        h.ax += (152 - h.ax) * d; h.ay += (150 - h.ay) * d;
        h.ary += (12 - h.ary) * d; h.ang += (0 - h.ang) * d;
    }
    return h;
}

}  // namespace

// Where the paws are (design units, before the body's sway): the raised one, the lower one.
Pt cat_high_paw(const MascotLook& l, std::uint32_t t) noexcept {
    const HighPaw h = high_paw(l, t);
    return {h.px() + l.sway * 0.5f, h.py};
}

Pt cat_low_paw(const MascotLook& l, std::uint32_t t) noexcept {
    Pt p{92, 160};
    switch (l.limbs) {
        case Limbs::Hold: {
            const float up = std::clamp(-l.head_dy / 3.0f, 0.0f, 1.0f);
            p = {102 + 6 * up, 136 - 16 * up};
            break;
        }
        case Limbs::Up: p = {70, 100}; break;
        case Limbs::Pat: p = {110, 166 - std::fabs(wave(t, 700)) * 8}; break;
        case Limbs::Rest: case Limbs::Wave: break;
    }
    return {p.x + l.sway * 0.5f, p.y};
}

void cat(const P& p, const MascotLook& l, std::uint32_t t) {
    const CatInk c = cat_ink(l.coat);
    const std::uint32_t base = c.base, ol = c.ol, inner = c.inner, ink = c.ink, soft = c.soft;
    // the head and the body move apart for the visit pose (both exactly p when all fields are zero)
    const P ph{p.cv, p.cx + l.sway * p.s, p.cy + l.head_dy * p.s, p.s};
    // the body only in whole pixels: the bell over the collar must not blend into odd colours at fractions
    const P pb{p.cv, p.cx + std::round(l.sway * 0.5f * p.s), p.cy, p.s};
    const HighPaw hp = high_paw(l, t);
    const bool sunk = paw_drop(l) > 0.5f;
    // the raised paw
    pb.oellipse(hp.ax, hp.ay, 11, hp.ary, base, ol, hp.ang);
    if (!sunk) {
        pb.ocircle(hp.px(), hp.py, 14, base, ol);
        pb.circle(hp.px(), hp.py + 4, 4, inner);
        pb.circle(hp.bx - 6 + hp.sw, hp.py - 4, 2, inner); pb.circle(hp.px(), hp.py - 7, 2, inner); pb.circle(hp.bx + 6 + hp.sw, hp.py - 4, 2, inner);
    }
    const bool full = l.limbs == Limbs::Pat;  // a round, full belly
    pb.oellipse(120, full ? 162 : 160, full ? 47 : 42, full ? 35 : 32, base, ol);
    if (l.coat == Coat::Calico) {
        pb.ellipse(140, 170, 16, 11, 0xE8954A);
        pb.ellipse(100, 182, 10, 6, 0x3A3438);
    }
    if (full) pb.ellipse(108, 152, 10, 6, 0xFFFFFF, -25, 70);
    if (sunk) pb.ocircle(hp.px(), hp.py, 11, base, ol);  // resting on the body
    const bool rest = l.limbs == Limbs::Rest || l.limbs == Limbs::Wave;
    if (rest) pb.ocircle(92, 160, 10, base, ol);
    if (l.cheeks)  // the outline of puffed cheeks, behind the head
        for (const float sgn : {-1.0f, 1.0f}) ph.ellipse(120 + sgn * 36, 114, 12.4f, 10.4f, ol);
    const Pt el[3] = {{82, 86}, {86, 52}, {110, 72}}, er[3] = {{158, 86}, {154, 52}, {130, 72}};
    ph.poly(el, 3, c.ear_l); ph.poly(er, 3, c.ear_r);
    for (int i = 0; i < 3; ++i) { ph.line(el[i].x, el[i].y, el[(i + 1) % 3].x, el[(i + 1) % 3].y, 1.0f, ol); ph.line(er[i].x, er[i].y, er[(i + 1) % 3].x, er[(i + 1) % 3].y, 1.0f, ol); }
    if (l.coat != Coat::Calico) {
        const Pt il[3] = {{90, 76}, {91, 62}, {102, 72}}, ir[3] = {{150, 76}, {149, 62}, {138, 72}};
        ph.poly(il, 3, inner); ph.poly(ir, 3, inner);
    }
    ph.oellipse(120, 100, 44, 36, base, ol);
    if (l.cheeks)
        for (const float sgn : {-1.0f, 1.0f}) ph.ellipse(120 + sgn * 36, 114, 11, 9, base);
    if (l.coat == Coat::Calico) {
        ph.ellipse(101, 79, 12, 8, 0xE8954A, -20);
        ph.ellipse(140, 79, 11, 8, 0x3A3438, 20);
    }
    if (l.wear.scarf) {
        scarf(pb, 88, 152, 132, 134);
    } else {
        pb.line(88, 132.5f, 152, 132.5f, 4.5f, 0xD8463A);
        pb.ocircle(120, 142, 7, 0xF2C14E, 0xB8892A);
        pb.line(120, 144, 120, 148, 0.7f, 0xB8892A);
    }
    const bool bl = blink_now(l, t);
    if (l.coat == Coat::Black && (l.face == Face::Open || l.face == Face::Worried) && !bl) {  // golden eyes with slits
        for (const float ex : {106.0f, 134.0f}) {
            ph.ellipse(ex, 98, 7, 8, 0xF2C14E);
            ph.ellipse(ex, 98, 2.2f, 6.5f, 0x1A1820);
            ph.circle(ex + 2.5f, 94.5f, 1.6f, 0xFFFFFF);
        }
    } else {
        eye(ph, 106, 98, 5, l.face, ink, bl);
        eye(ph, 134, 98, 5, l.face, ink, bl);
    }
    if (l.face == Face::Worried) brows(ph, 106, 134, 88, 5, ink);
    const Pt nose[3] = {{116, 106}, {124, 106}, {120, 111}};
    ph.poly(nose, 3, l.coat == Coat::Black ? 0xC97A8A : 0xE88A8A);
    switch (l.face) {
        case Face::Open: case Face::Happy: case Face::Asleep:
            ph.arc(116.5f, 112, 3.5f, kPi * 0.1f, kPi * 0.9f, 0.9f, ink);
            ph.arc(123.5f, 112, 3.5f, kPi * 0.1f, kPi * 0.9f, 0.9f, ink);
            break;
        case Face::Half: ph.line(114, 115, 126, 115, 0.9f, ink); break;
        case Face::Worried: ph.ellipse(120, 116, 2.5f, 3, 0x7A2430); break;
    }
    if (l.chew != 0) {  // the mouth open: chewing, a yawn
        const float o = std::fabs(l.chew);
        ph.ellipse(120, 116 + o, 2.8f + o, 0.8f + 2.6f * o, 0x7A2430);
        if (o > 0.5f) ph.ellipse(120, 117.5f + 2 * o, 1.8f + o, 1.0f + o * 0.6f, 0xE88A8A);
    }
    for (const float sgn : {-1.0f, 1.0f}) {
        ph.line(120 + sgn * 40, 106, 120 + sgn * 24, 108, 0.7f, soft);
        ph.line(120 + sgn * 40, 114, 120 + sgn * 24, 112, 0.7f, soft);
    }
    if (l.coat != Coat::Black) {
        ph.ellipse(96, 114, 6, 3.5f, 0xF4A9A8, 0, 180);
        ph.ellipse(144, 114, 6, 3.5f, 0xF4A9A8, 0, 180);
    }
    if (l.wear.hat) knitted_hat(ph, 120, 72, 30, 14);
    if (l.wear.summer && l.limbs == Limbs::Rest) {  // a paper fan in the low paw
        const float f = wave(t, 900) * 4;
        const Pt fan[5] = {{92, 158}, {62 + f, 136}, {66 + f, 126}, {74 + f, 120}, {84 + f, 118}};
        pb.poly(fan, 5, 0xE05A6A);
        for (int i = 1; i <= 3; ++i) pb.line(92, 158, fan[i].x + 1, fan[i].y + 1, 0.6f, 0xFFFFFF);
        pb.ocircle(92, 160, 10, base, ol);
    }
    if (!rest) {  // the lower paw at work: an arm from the shoulder, in front of the chest
        const Pt lp = cat_low_paw(l, t);
        const float x = lp.x - l.sway * 0.5f, y = lp.y;
        const float sx = l.limbs == Limbs::Up ? 90.0f : 96.0f, sy = l.limbs == Limbs::Up ? 146.0f : 164.0f;
        pb.line(sx, sy, x, y, 8.4f, ol);
        pb.line(sx, sy, x, y, 7.0f, base);
        pb.ocircle(x, y, 10, base, ol);
        pb.circle(x - 3, y - 4, 1.8f, inner); pb.circle(x + 1, y - 6, 1.8f, inner); pb.circle(x + 5, y - 4, 1.8f, inner);
    }
}

Anchors cat_anchors() noexcept {
    // hat: between the ears on the crown; hold: the lower paw at the chest (Limbs::Hold); hand_r: the raised paw
    return {{120, 67}, 44, {102, 136}, {120, 114}, {120, 166}, 192, {92, 160}, {170, 96}};
}

}  // namespace screen::mdraw

namespace screen {

using mdraw::hex;
using mdraw::kDeg;
using mdraw::kPi;
using mdraw::wave;

void draw_dog(const Canvas& cv, float x, float y, float s, float face, DogPose pose, std::uint32_t t) noexcept {
    constexpr std::uint32_t D = 0x1E1C22, EAR = 0x121015, SNOUT = 0x2E2B34, COLLAR = 0xD8463A;
    const float f = face >= 0 ? 1.0f : -1.0f;
    auto X = [&](float dx) { return x + dx * s * f; };
    auto Y = [&](float dy) { return y + dy * s; };
    auto c = [&](float dx, float dy, float r, std::uint32_t col) { draw::circle(cv, X(dx), Y(dy), r * s, hex(col)); };
    auto e = [&](float dx, float dy, float rx, float ry, std::uint32_t col, float deg = 0) {
        draw::ellipse(cv, X(dx), Y(dy), rx * s, ry * s, hex(col), deg * kDeg * f);
    };
    auto l = [&](float x0, float y0, float x1, float y1, float r, std::uint32_t col) {
        draw::capsule(cv, X(x0), Y(y0), X(x1), Y(y1), r * s, hex(col));
    };
    const float wag = wave(t, 360) * 4;
    switch (pose) {
        case DogPose::Stand: {
            const float step = wave(t, 500) * 2;
            l(-14, -4, -18 + wag * 0.5f, -20, 2.5f, D);
            l(-12, 4, -12 - step, 14, 3, D); l(-4, 5, -4 + step, 14, 3, D);
            l(6, 5, 6 - step, 14, 3, D); l(13, 4, 13 + step, 14, 3, D);
            e(0, 0, 18, 10, D);
            c(16, -12, 10, D);
            e(25, -9, 6.5f, 4.5f, SNOUT);
            c(30, -10, 2, 0x000000);
            e(10, -10, 4, 8, EAR, 15);
            c(19, -15, 1.6f, 0xFFFFFF);
            l(8, -5, 10, 1, 1.6f, COLLAR);
            e(26, -3, 2.5f, 3.5f, 0xF07C8C);
            break;
        }
        case DogPose::Sit:
            l(-9, 12, -20, 8 + wag * 0.4f, 2.5f, D);
            e(0, 0, 12, 16, D);
            e(-4, 14, 4, 3, D); e(6, 14, 4, 3, D);
            c(3, -20, 11, D);
            e(12, -18, 6.5f, 4.5f, SNOUT);
            c(17, -19, 2, 0x000000);
            e(-4, -18, 4, 9, EAR, 10);
            c(6, -24, 1.6f, 0xFFFFFF);
            l(-7, -9, 9, -9, 1.8f, COLLAR);
            e(14, -12, 2.2f, 3, 0xF07C8C);
            break;
        case DogPose::Sleep: {
            const float breathe = wave(t, 3000) * 0.8f;
            e(0, 0, 26, 11 + breathe, D);
            c(22, 2, 10, D);
            e(16, 2, 4, 8, EAR, 60);
            draw::arc(cv, X(25), Y(0), 3 * s, kPi * 0.15f, kPi * 0.85f, 0.7f * s, hex(0x6A6574));
            l(12, -6, 12, 6, 1.8f, COLLAR);
            break;
        }
    }
}

}  // namespace screen
