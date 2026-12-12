// screen: the new mascots (bunny, stag, lucky cat, penguin): faces, clothes, the dispatch to each animal's drawing
// (mascot_<animal>.cpp, shared helpers in mascot_draw.hpp), and their home page. Pure C++.
#include "screen/core/mascot_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "screen/core/day.hpp"
#include "screen/core/draw.hpp"
#include "screen/core/mascot_draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/props.hpp"
#include "screen/core/view.hpp"

namespace screen {

namespace {

using draw::hex;
using mdraw::ph;
using mdraw::wave;

}  // namespace

Face face_for(Mood m) noexcept {
    switch (m) {
        case Mood::VeryGood: return Face::Happy;
        case Mood::Good: return Face::Open;
        case Mood::Okay: return Face::Half;
        case Mood::Bad: return Face::Worried;
        case Mood::Sleepy: return Face::Asleep;
    }
    return Face::Open;
}

Wear wear_for(bool weather_ok, const weather::Forecast& w) noexcept {
    Wear r;
    if (!weather_ok) return r;
    r.hat = r.scarf = w.temp_c < kColdC;
    r.summer = w.temp_c >= kHotC;
    return r;
}

void draw_mascot(const Canvas& cv, float cx, float cy, float s, const MascotLook& l, std::uint32_t t) noexcept {
    const mdraw::P p{cv, cx, cy, s};
    switch (l.who) {
        case Mascot::Bunny: mdraw::bunny(p, l, t); break;
        case Mascot::Stag: mdraw::stag(p, l, t); break;
        case Mascot::Cat: mdraw::cat(p, l, t); break;
        case Mascot::Penguin: mdraw::penguin(p, l, t); break;
        case Mascot::Squirrel: break;  // drawn by draw_squirrel
    }
}

Anchors mascot_anchors(Mascot m) noexcept {
    switch (m) {
        case Mascot::Bunny: return mdraw::bunny_anchors();
        case Mascot::Stag: return mdraw::stag_anchors();
        case Mascot::Cat: return mdraw::cat_anchors();
        case Mascot::Penguin: return mdraw::penguin_anchors();
        case Mascot::Squirrel: break;  // not drawn by draw_mascot
    }
    return mdraw::bunny_anchors();
}

void render_mascot_home(const Canvas& cv, const Inputs& in) noexcept {
    static constexpr const char* kDays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    static constexpr const char* kMonths[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                              "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
    const std::uint32_t t = in.t_ms;
    HomeData h;
    h.t_ms = t;
    h.alert = in.alert;
    render_background(cv, h);

    const auto white = hex(0xFFFFFF), soft = hex(0xE6ECFF);
    char buf[32];
    if (in.time_valid) std::snprintf(buf, sizeof buf, (in.second & 1) ? "%02d:%02d" : "%02d %02d", in.hour, in.minute);
    else std::snprintf(buf, sizeof buf, "--:--");
    draw::label(cv, 44, 7, white, buf);
    if (in.time_valid) {
        std::snprintf(buf, sizeof buf, "%s %d %s", kDays[in.weekday % 7], in.day, kMonths[(in.month + 11) % 12]);
        draw::label(cv, 100, 2, soft, buf);
    }
    char inside[12] = "--", outside[12] = "--";
    if (in.sensor_ok) std::snprintf(inside, sizeof inside, "%.0f^", static_cast<double>(in.reading.temp_c));
    if (in.weather_ok) std::snprintf(outside, sizeof outside, "%.0f^", static_cast<double>(in.weather.temp_c));
    std::snprintf(buf, sizeof buf, "IN %s OUT %s", inside, outside);
    draw::label(cv, 120, 2, soft, buf);
    if (in.weather_ok) {
        const auto& w = in.weather;
        if (w.precip_pct >= 20)
            std::snprintf(buf, sizeof buf, "%.0f-%.0f^ RAIN %d%%", static_cast<double>(w.min_c), static_cast<double>(w.max_c), w.precip_pct);
        else
            std::snprintf(buf, sizeof buf, "LO %.0f^ HI %.0f^", static_cast<double>(w.min_c), static_cast<double>(w.max_c));
        draw::label(cv, 138, 2, hex(0xDDF0FF), buf);
    }

    // the air level, in words and on the mascot's face
    const Mood m = in.sensor_ok ? mood_for(in.quality.level) : Mood::Sleepy;
    std::uint32_t col = 0xDDF0FF;
    switch (m) {
        case Mood::VeryGood: col = 0xA8F5A0; break;
        case Mood::Good: col = 0xDDF0FF; break;
        case Mood::Okay: col = 0xFFE39A; break;
        case Mood::Bad: col = 0xFFA090; break;
        case Mood::Sleepy: col = 0xC8C8E8; break;
    }
    const char* word = (m == Mood::Bad && (t / 2000u) % 2u) ? "OPEN WINDOW" : nullptr;
    if (!word) { std::snprintf(buf, sizeof buf, "AIR %s", mood_label(m)); word = buf; }
    draw::label(cv, 158, 2, hex(col), word);

    MascotLook l;
    l.who = in.mascot;
    l.face = face_for(m);
    l.wear = wear_for(in.weather_ok, in.weather);
    l.coat = in.time_valid ? cat_coat(cal::day_number(in.year, in.month, in.day)) : Coat::Calico;
    l.wave = m == Mood::VeryGood || m == Mood::Good;
    const float hop = m == Mood::VeryGood ? std::fabs(wave(t, 1200)) * 5.0f : 0.0f;
    constexpr float kS = 0.55f, kCx = 120;
    const float cy = in.mascot == Mascot::Penguin ? 214.0f : 232.0f;  // the penguin has no ears to peek with
    draw_mascot(cv, kCx, cy - hop, kS, l, t);
    switch (m) {
        case Mood::VeryGood:
            for (int i = 0; i < 3; ++i) {
                const float tw = (wave(t + static_cast<std::uint32_t>(i) * 500u, 1500) + 1) * 0.5f;
                const float sx = i == 1 ? 158.0f : 84.0f + static_cast<float>(i) * 6;
                draw::sparkle(cv, sx, 200 + static_cast<float>(i) * 9, 3 + tw * 3, hex(0xFFF6C8), 140 + static_cast<int>(tw * 116));
            }
            break;
        case Mood::Bad: props::sweat_drop(cv, 146, 204, 1.2f, t); break;
        case Mood::Sleepy:
            for (int i = 0; i < 3; ++i) {
                const float k = ph(t + static_cast<std::uint32_t>(i) * 1000u, 3000);
                if (k > 0.85f) continue;
                draw_text(cv, static_cast<int>(146 + k * 10), static_cast<int>(210 - k * 26), 1 + (k > 0.4f), hex(0xE8E8FF), "Z");
            }
            break;
        default: break;
    }
}

}  // namespace screen
