// screen: the new mascots' visit page, see visit_view.hpp. Pure C++.
#include "screen/core/visit_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "screen/core/draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/props.hpp"
#include "screen/core/shop.hpp"
#include "screen/core/sky.hpp"

namespace screen {

// ---- the beat and the clock ------------------------------------------------------------------------------------

Beat visit_beat(float k) noexcept {
    k = std::clamp(k, 0.0f, 1.0f);
    if (k < kNoticeEnd) return {Phase::Notice, k / kNoticeEnd};
    if (k < kReceiveEnd) return {Phase::Receive, (k - kNoticeEnd) / (kReceiveEnd - kNoticeEnd)};
    if (k < kEnjoyEnd) return {Phase::Enjoy, (k - kReceiveEnd) / (kEnjoyEnd - kReceiveEnd)};
    return {Phase::Thanks, std::min(1.0f, (k - kEnjoyEnd) / (1.0f - kEnjoyEnd))};
}

void ReactClock::start(std::uint32_t now, std::uint32_t dur_ms) noexcept {
    start_ = now;
    dur_ = std::max<std::uint32_t>(dur_ms, 1);
    active_ = true;
    held_ = false;
}

void ReactClock::hold(std::uint32_t now) noexcept {
    if (!active_) return;
    if (!held_) {
        held_ = true;
        held_since_ = now;
        held_elapsed_ = std::min(now - start_, dur_);
    } else if (now - held_since_ > kMaxWaitMs) {
        stop();
    }
}

void ReactClock::resume(std::uint32_t now) noexcept {
    if (!active_ || !held_) return;
    held_ = false;
    start_ = now - held_elapsed_;
}

void ReactClock::skip_to_thanks(std::uint32_t now) noexcept {
    if (!active_ || held_) return;
    const std::uint32_t thanks = dur_ / 100u * 85u + dur_ % 100u * 85u / 100u;
    if (now - start_ < thanks) start_ = now - thanks;
}

void ReactClock::extend(std::uint32_t now) noexcept {
    if (!active_) return;
    const std::uint32_t enjoy = dur_ / 100u * 25u + dur_ % 100u * 25u / 100u;
    auto back = [&](std::uint32_t e) {  // 4 s back, but not before the start of Enjoy once it got there
        const std::uint32_t floor = std::min(e, enjoy);
        return e > floor + kExtendMs ? e - kExtendMs : floor;
    };
    if (held_) held_elapsed_ = back(held_elapsed_);
    else start_ = now - back(std::min(now - start_, dur_));
}

std::optional<float> ReactClock::progress(std::uint32_t now) const noexcept {
    if (!active_ || held_) return std::nullopt;
    const std::uint32_t e = now - start_;
    if (e >= dur_) return std::nullopt;
    return static_cast<float>(e) / static_cast<float>(dur_);
}

// ---- words -----------------------------------------------------------------------------------------------------

const char* visit_word(Mascot m, const Reaction& r, int hour) noexcept {
    if (r.unbox) return "LOOK AT ME!";
    switch (r.action) {
        case Action::Feed:
            if (r.too_full) return "TOO FULL!";
            return m == Mascot::Bunny ? "MUNCH!" : m == Mascot::Penguin ? "GULP!" : "YUM!";
        case Action::Coffee:
            return m == Mascot::Bunny ? "CARROT JUICE!" : m == Mascot::Cat ? "TEA TIME!" : "CHEERS!";
        case Action::Party: return "PARTY!";
        case Action::Pet:
            switch (m) {
                case Mascot::Stag: return "HEHE";
                case Mascot::Cat: return "PURRR";
                case Mascot::Penguin: return "HAPPY FEET";
                default: return "SNUGGLE!";
            }
        case Action::Play:
            switch (m) {
                case Mascot::Bunny: return "BINKY!";
                case Mascot::Stag: return "HEADER!";
                case Mascot::Cat: return "GOT IT!";
                case Mascot::Penguin: return "SNOWBALL!";
                default: return "CATCH!";
            }
        case Action::Water:
            switch (m) {
                case Mascot::Bunny: return "GROW, CARROTS!";
                case Mascot::Cat: return "BAMBOO TIME";
                case Mascot::Penguin: return "FLOWER POWER";
                default: return "FRESH WATER!";
            }
        case Action::GoodNight: return hour >= 5 && hour < 18 ? "NAP TIME" : "NIGHT NIGHT";
        case Action::Gift: return r.new_gift ? "FOR ME? THANKS!" : "THANK YOU!";
    }
    return "";
}

const char* treat_label(Mascot m, int i) noexcept {
    static constexpr const char* kTreats[kMascotCount][kTreatCount] = {
        {"ACORN", "HAZELNUT", "BERRY"},          // squirrel
        {"CARROT", "CLOVER", "STRAWBERRY"},      // bunny
        {"APPLE", "CHESTNUT", "BLACKBERRY"},     // stag
        {"FISH", "MILK", "SHRIMP"},              // cat
        {"HERRING", "SHRIMP", "BISCUIT"},        // penguin
    };
    const int who = static_cast<int>(m);
    if (who < 0 || who >= kMascotCount || i < 0 || i >= kTreatCount) return "TREAT";
    return kTreats[who][i];
}

// ---- the page --------------------------------------------------------------------------------------------------

namespace {

using draw::hex;
constexpr float kPi = 3.14159265f;
float ph(std::uint32_t t, std::uint32_t period) noexcept { return static_cast<float>(t % period) / static_cast<float>(period); }

void call_visit(Mascot m, const VisitCtx& ctx, MascotLook& l, bool front) noexcept {
    switch (m) {
        case Mascot::Bunny: visit_bunny(ctx, l, front); break;
        case Mascot::Stag: visit_stag(ctx, l, front); break;
        case Mascot::Cat: visit_cat(ctx, l, front); break;
        case Mascot::Penguin: visit_penguin(ctx, l, front); break;
        case Mascot::Squirrel: break;  // friend_view
    }
}

// A centred label that may contain '+' (the font has none): drawn as a small cross in its place.
void plus_label(const Canvas& cv, int y, int scale, gfx::Rgb565be color, const char* s) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%s", s);
    for (char* c = buf; *c; ++c) if (*c == '+') *c = ' ';
    draw::label(cv, y, scale, color, buf);
    const int x0 = (gfx::kScreen - text_width(buf, scale)) / 2, off = std::max(1, scale / 2);
    for (int i = 0; buf[i]; ++i) {
        if (s[i] != '+') continue;
        const int x = x0 + i * 6 * scale;
        for (const int o : {off, 0}) {
            const gfx::Rgb565be c = o ? hex(0x1a1a2e) : color;
            cv.rect(x + o, y + 3 * scale + o, 5 * scale, scale, c);
            cv.rect(x + 2 * scale + o, y + scale + o, scale, 5 * scale, c);
        }
    }
}

Face face_now(const Reaction& r, Beat b) {
    if (b.phase == Phase::Notice || b.phase == Phase::Receive) return Face::Open;
    if (r.action == Action::GoodNight && !r.unbox) return Face::Asleep;
    if (r.action == Action::Feed && r.too_full && b.phase == Phase::Enjoy) return Face::Open;
    return Face::Happy;
}

}  // namespace

void render_mascot_visit(const Canvas& cv, const Inputs& in) noexcept {
    const std::uint32_t t = in.t_ms;
    const Reaction& r = in.react.r;
    const float k = std::clamp(in.react.k, 0.0f, 1.0f);
    const Beat b = visit_beat(k);
    const Mascot who = in.mascot;
    const Anchors a = mascot_anchors(who);

    mascot_outdoor(cv, in, t);
    if (in.alert) {  // the air alarm (normally the visit waits for the ack): a red glow pulsing from the top
        const int pulse = static_cast<int>((std::sin(2 * kPi * ph(t, 1600)) + 1) * 50) + 40;
        draw::circle(cv, 120, -70, 190, hex(0xFF5A4A), pulse);
    }
    if (in.weather_ok) sky::precipitation(cv, weather::now_sky(in.weather), t);

    MascotLook l;
    l.who = who;
    l.coat = in.time_valid ? cat_coat(cal::day_number(in.year, in.month, in.day)) : Coat::Calico;
    l.wear = wear_for(in.weather_ok, in.weather);
    l.face = face_now(r, b);

    const VisitCtx ctx{cv, in, b, kVisitCx, kVisitCy, kVisitScale, t};
    if (!r.unbox) call_visit(who, ctx, l, false);
    const VisitCtx body{cv, in, b, kVisitCx, kVisitCy - l.lift * kVisitScale, kVisitScale, t};
    draw_mascot(cv, body.cx, body.cy, body.s, l, t);

    // a shop hat sits on the hat anchor (not over the knitted hat, the party hat or the nightcap)
    const bool own_hat = r.action == Action::Party || r.action == Action::GoodNight;
    const bool boxed = r.unbox && k < 0.4f;  // the new hat is still in its box
    if ((in.addons & kAddonShop) && !l.wear.hat && !boxed && (r.unbox || !own_hat)) {
        const Look look = look_now(in);
        if (look.hat >= 0) props::shop_hat(cv, shop_item(look.hat).art, body.X(a.hat.x + l.sway), body.Y(a.hat.y + l.head_dy), a.hat_w * body.s, t);
    }

    if (r.unbox) {  // a new thing from the shop: the box shakes, the lid pops, sparkles
        if (k < 0.4f) {
            const float shake = k > 0.25f ? std::sin(static_cast<float>(t) / 40.0f) * 2 : 0.0f;
            props::present(cv, body.X(a.hold.x) + shake, body.Y(a.feet_y) - 2, 2.0f, t);
        } else {
            for (int i = 0; i < 6; ++i) {
                const float an = static_cast<float>(i) * kPi / 3 + static_cast<float>(t) / 500.0f;
                const float tw = std::fabs(std::sin(static_cast<float>(t) / 180.0f + static_cast<float>(i)));
                draw::sparkle(cv, body.X(120) + std::cos(an) * 56, body.Y(110) + std::sin(an) * 48, 3 + 4 * tw,
                              hex(i & 1 ? 0xFFE27A : 0xFFFFFF));
            }
        }
    } else {
        call_visit(who, body, l, true);
    }

    // Notice: it looks up, a "!" (unless the caption has news); Thanks: hearts
    const float head_x = body.X(a.hat.x + l.sway), head_y = body.Y(a.hat.y + l.head_dy);
    if (b.phase == Phase::Notice && !r.welcome_back && !r.level_up && !r.unbox) {
        const int x = static_cast<int>(body.X(166)), y = static_cast<int>(head_y) - 18;
        draw_text(cv, x + 2, y + 2, 4, hex(0x1a1a2e), "!");
        draw_text(cv, x, y, 4, hex(0xFFF2B8), "!");
    }
    if (b.phase == Phase::Thanks && !r.unbox) props::hearts_rising(cv, head_x + 26, head_y + 10, t);

    // the captions, on soft plates like the air page
    auto plate = [&](int y, int h, int w) {
        draw::capsule(cv, 120 - w / 2.0f, y + h / 2.0f, 120 + w / 2.0f, y + h / 2.0f, h / 2.0f + 3, hex(0x1A2233), 70);
    };
    plate(22, 14, 116);
    plate(180, 42, 136);
    const auto white = hex(0xFFFFFF), pink = hex(0xFF8FA8);
    char buf[32];
    if (in.sensor_ok) std::snprintf(buf, sizeof buf, "%.1f^C %.0f%%", static_cast<double>(in.reading.temp_c), static_cast<double>(in.reading.rh));
    else std::snprintf(buf, sizeof buf, "NO SENSOR");
    draw::label(cv, 22, 2, white, buf);

    const char* top = visit_word(who, r, in.time_valid ? in.hour : -1);
    if (r.unbox && k < 0.4f) top = "WHAT'S INSIDE?";
    else if (r.welcome_back && k < 0.4f) top = "YOU'RE BACK!";
    else if (r.level_up && k < 0.7f) { std::snprintf(buf, sizeof buf, "%s!", level_name(r.level)); top = buf; }
    if (in.alert) top = "OPEN WINDOW";
    const bool big = text_width(top, 3) <= 140;
    draw::label(cv, big ? 180 : 186, big ? 3 : 2, hex(0xFFF2B8), top);

    char bottom[32];
    if (r.unbox) {
        std::snprintf(bottom, sizeof bottom, "%s", k >= 0.4f ? shop_item(r.item).name : "");
    } else if (b.phase == Phase::Thanks && (r.gain > 0 || r.coins > 0)) {
        if (r.gain > 0 && r.coins > 0) std::snprintf(bottom, sizeof bottom, "+%d# +%dC", r.gain, r.coins);
        else if (r.gain > 0) std::snprintf(bottom, sizeof bottom, "+%d#", r.gain);
        else std::snprintf(bottom, sizeof bottom, "+%dC", r.coins);
    } else if (in.pet_name[0] && level(in.bond) >= 2 && ph(t, 6000) > 0.5f) {
        std::snprintf(bottom, sizeof bottom, "I'M %s", in.pet_name);
    } else {
        int i = 0;
        for (; i <= std::clamp(level(in.bond), 0, kLevels - 1); ++i) bottom[i] = '#';
        bottom[i] = 0;
    }
    plus_label(cv, 208, 2, pink, bottom);

    // fade in over the first 0.3 s
    const float ms = k * static_cast<float>(reaction_ms(r.action));
    if (ms < 300) draw::dim(cv, static_cast<int>(ms * 256 / 300));
}

}  // namespace screen
