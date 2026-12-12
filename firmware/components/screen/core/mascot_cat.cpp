// screen: drawing the lucky cat and her small black dog. Pure C++.
#include "screen/core/mascot_draw.hpp"

namespace screen::mdraw {

// ---- the lucky cat: sitting, collar with a bell, one paw raised (it beckons when `wave`) ----------------------

void cat(const P& p, const MascotLook& l, std::uint32_t t) {
    std::uint32_t base = 0xFFFDF8, ol = 0x5A4A44, inner = 0xF4A9A8, ink = 0x3A2E2A, soft = 0x5A4A44;
    std::uint32_t ear_l = 0xE8954A, ear_r = 0x3A3438;
    if (l.coat == Coat::Gold) { base = 0xEAB83E; ol = 0xA57A1E; inner = 0xF7D57A; ink = 0x5E3B12; soft = 0xA57A1E; ear_l = ear_r = base; }
    if (l.coat == Coat::Black) { base = 0x2D2B36; ol = 0x1E1C24; inner = 0xC97A8A; ink = 0xC9C2D6; soft = 0xC9C2D6; ear_l = ear_r = base; }
    const float sway = l.wave ? wave(t, 1200) * 5.0f : 0.0f;
    // the raised paw
    p.oellipse(160 + sway * 0.4f, 126, 11, 22, base, ol, 20 + sway);
    p.ocircle(170 + sway, 96, 14, base, ol);
    p.circle(170 + sway, 100, 4, inner);
    p.circle(164 + sway, 92, 2, inner); p.circle(170 + sway, 89, 2, inner); p.circle(176 + sway, 92, 2, inner);
    p.oellipse(120, 160, 42, 32, base, ol);
    if (l.coat == Coat::Calico) {
        p.ellipse(140, 170, 16, 11, 0xE8954A);
        p.ellipse(100, 182, 10, 6, 0x3A3438);
    }
    p.ocircle(92, 160, 10, base, ol);
    const Pt el[3] = {{82, 86}, {86, 52}, {110, 72}}, er[3] = {{158, 86}, {154, 52}, {130, 72}};
    p.poly(el, 3, ear_l); p.poly(er, 3, ear_r);
    for (int i = 0; i < 3; ++i) { p.line(el[i].x, el[i].y, el[(i + 1) % 3].x, el[(i + 1) % 3].y, 1.0f, ol); p.line(er[i].x, er[i].y, er[(i + 1) % 3].x, er[(i + 1) % 3].y, 1.0f, ol); }
    if (l.coat != Coat::Calico) {
        const Pt il[3] = {{90, 76}, {91, 62}, {102, 72}}, ir[3] = {{150, 76}, {149, 62}, {138, 72}};
        p.poly(il, 3, inner); p.poly(ir, 3, inner);
    }
    p.oellipse(120, 100, 44, 36, base, ol);
    if (l.coat == Coat::Calico) {
        p.ellipse(101, 79, 12, 8, 0xE8954A, -20);
        p.ellipse(140, 79, 11, 8, 0x3A3438, 20);
    }
    if (l.wear.scarf) {
        scarf(p, 88, 152, 132, 134);
    } else {
        p.line(88, 132.5f, 152, 132.5f, 4.5f, 0xD8463A);
        p.ocircle(120, 142, 7, 0xF2C14E, 0xB8892A);
        p.line(120, 144, 120, 148, 0.7f, 0xB8892A);
    }
    const bool bl = blink_now(l, t);
    if (l.coat == Coat::Black && (l.face == Face::Open || l.face == Face::Worried) && !bl) {  // golden eyes with slits
        for (const float ex : {106.0f, 134.0f}) {
            p.ellipse(ex, 98, 7, 8, 0xF2C14E);
            p.ellipse(ex, 98, 2.2f, 6.5f, 0x1A1820);
            p.circle(ex + 2.5f, 94.5f, 1.6f, 0xFFFFFF);
        }
    } else {
        eye(p, 106, 98, 5, l.face, ink, bl);
        eye(p, 134, 98, 5, l.face, ink, bl);
    }
    if (l.face == Face::Worried) brows(p, 106, 134, 88, 5, ink);
    const Pt nose[3] = {{116, 106}, {124, 106}, {120, 111}};
    p.poly(nose, 3, l.coat == Coat::Black ? 0xC97A8A : 0xE88A8A);
    switch (l.face) {
        case Face::Open: case Face::Happy: case Face::Asleep:
            p.arc(116.5f, 112, 3.5f, kPi * 0.1f, kPi * 0.9f, 0.9f, ink);
            p.arc(123.5f, 112, 3.5f, kPi * 0.1f, kPi * 0.9f, 0.9f, ink);
            break;
        case Face::Half: p.line(114, 115, 126, 115, 0.9f, ink); break;
        case Face::Worried: p.ellipse(120, 116, 2.5f, 3, 0x7A2430); break;
    }
    for (const float sgn : {-1.0f, 1.0f}) {
        p.line(120 + sgn * 40, 106, 120 + sgn * 24, 108, 0.7f, soft);
        p.line(120 + sgn * 40, 114, 120 + sgn * 24, 112, 0.7f, soft);
    }
    if (l.coat != Coat::Black) {
        p.ellipse(96, 114, 6, 3.5f, 0xF4A9A8, 0, 180);
        p.ellipse(144, 114, 6, 3.5f, 0xF4A9A8, 0, 180);
    }
    if (l.wear.hat) knitted_hat(p, 120, 72, 30, 14);
    if (l.wear.summer) {  // a paper fan in the low paw
        const float f = wave(t, 900) * 4;
        const Pt fan[5] = {{92, 158}, {62 + f, 136}, {66 + f, 126}, {74 + f, 120}, {84 + f, 118}};
        p.poly(fan, 5, 0xE05A6A);
        for (int i = 1; i <= 3; ++i) p.line(92, 158, fan[i].x + 1, fan[i].y + 1, 0.6f, 0xFFFFFF);
        p.ocircle(92, 160, 10, base, ol);
    }
}

Anchors cat_anchors() noexcept {
    // placeholder values (the cat chunk refines them): hold = the lower paw, hand_r = the raised paw
    return {{120, 68}, 48, {92, 160}, {120, 114}, {120, 166}, 192, {92, 160}, {170, 96}};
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
