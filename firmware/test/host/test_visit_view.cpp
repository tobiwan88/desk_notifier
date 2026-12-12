// The new mascots' visits (screen/core/visit_view): the beat, the clock, the words, the anchors, and that every
// animal reacts in its own scene, never with the squirrel's fur.
#include <cstring>
#include <string>
#include <vector>

#include "doctest.h"
#include "screen/core/draw.hpp"
#include "screen/core/mascot_view.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/visit_view.hpp"

using namespace screen;

namespace {

Inputs visit_inputs(Mascot m, Action a, int item = 0) {
    Inputs in;
    in.time_valid = true; in.year = 2026; in.month = 10; in.day = 14; in.weekday = 3; in.hour = 11; in.minute = 20;
    in.sensor_ok = true; in.reading = {22.4f, 46, 1013, 90000, true};
    in.quality = {84, sensor::Level::Good};
    in.weather_ok = true; in.weather = {12.4f, true, 3, weather::Sky::Cloudy, 15.2f, 6.1f, 20};
    in.mascot = m;
    in.profile = default_profile(m);
    in.react.active = true;
    in.react.r.action = a;
    in.react.r.item = item;
    in.react.r.gain = 3;
    in.react.r.coins = 1;
    in.bond.score = 45; in.bond.best = 2;
    in.t_ms = 123456;
    return in;
}

bool fits(const char* s) { return text_width(s, 3) <= 140 || text_width(s, 2) <= 180; }

}  // namespace

TEST_CASE("visit_beat: four phases at 0.10, 0.25, 0.85, e rises within each") {
    CHECK(visit_beat(0.0f).phase == Phase::Notice);
    CHECK(visit_beat(0.099f).phase == Phase::Notice);
    CHECK(visit_beat(0.10f).phase == Phase::Receive);
    CHECK(visit_beat(0.249f).phase == Phase::Receive);
    CHECK(visit_beat(0.25f).phase == Phase::Enjoy);
    CHECK(visit_beat(0.849f).phase == Phase::Enjoy);
    CHECK(visit_beat(0.85f).phase == Phase::Thanks);
    CHECK(visit_beat(1.0f).phase == Phase::Thanks);
    CHECK(visit_beat(-1.0f).phase == Phase::Notice);
    CHECK(visit_beat(2.0f).e == doctest::Approx(1.0f));
    CHECK(visit_beat(0.0f).e == doctest::Approx(0.0f));
    CHECK(visit_beat(0.10f).e == doctest::Approx(0.0f));
    CHECK(visit_beat(0.55f).e == doctest::Approx(0.5f));
    Beat prev = visit_beat(0);
    for (int i = 1; i <= 1000; ++i) {
        const Beat b = visit_beat(static_cast<float>(i) / 1000.0f);
        CHECK(b.e >= 0.0f);
        CHECK(b.e <= 1.0f);
        if (b.phase == prev.phase) CHECK(b.e >= prev.e);
        else CHECK(static_cast<int>(b.phase) == static_cast<int>(prev.phase) + 1);
        prev = b;
    }
}

TEST_CASE("ReactClock: plays, holds for the alarm, skips to thanks, extends") {
    ReactClock c;
    CHECK_FALSE(c.progress(0));
    c.start(1000, 12000);
    CHECK(*c.progress(1000) == doctest::Approx(0.0f));
    CHECK(*c.progress(7000) == doctest::Approx(0.5f));
    CHECK_FALSE(c.progress(13000));

    // the alarm holds it where it was, the ack lets it carry on
    c.start(0, 12000);
    c.hold(6000);
    CHECK(c.held());
    CHECK_FALSE(c.progress(9000));
    c.hold(9000);
    c.resume(20000);
    CHECK_FALSE(c.held());
    CHECK(*c.progress(20000) == doctest::Approx(0.5f));
    // held longer than 15 minutes: dropped
    c.start(0, 12000);
    c.hold(100);
    c.hold(100 + ReactClock::kMaxWaitMs);
    CHECK(c.active());
    c.hold(101 + ReactClock::kMaxWaitMs);
    CHECK_FALSE(c.active());
    CHECK_FALSE(c.progress(200 + ReactClock::kMaxWaitMs));

    // the button: straight to thanks, never backwards
    c.start(0, 12000);
    c.skip_to_thanks(1000);
    CHECK(*c.progress(1000) == doctest::Approx(0.85f));
    CHECK(visit_beat(*c.progress(1000)).phase == Phase::Thanks);
    c.start(0, 12000);
    c.skip_to_thanks(11000);
    CHECK(*c.progress(11000) == doctest::Approx(11.0f / 12));

    // the same action again: 4 s more, not back before Enjoy
    c.start(0, 12000);
    c.extend(8000);
    CHECK(*c.progress(8000) == doctest::Approx(4.0f / 12));
    c.start(0, 12000);
    c.extend(5000);
    CHECK(*c.progress(5000) == doctest::Approx(0.25f));
    c.start(0, 12000);
    c.extend(1000);
    CHECK(*c.progress(1000) == doctest::Approx(1.0f / 12));
    c.start(0, 12000);
    c.extend(11500);
    CHECK(*c.progress(11500) == doctest::Approx(7.5f / 12));
    // extended while held: applies when it carries on
    c.start(0, 12000);
    c.hold(9000);
    c.extend(9500);
    c.resume(30000);
    CHECK(*c.progress(30000) == doctest::Approx(5.0f / 12));

    // the millisecond counter wraps
    c.start(0xFFFFF000u, 12000);
    CHECK(*c.progress(0xFFFFF000u + 6000u) == doctest::Approx(0.5f));
}

TEST_CASE("anchors are plausible for every new mascot") {
    for (int mi = 1; mi < kMascotCount; ++mi) {
        CAPTURE(mi);
        const Anchors a = mascot_anchors(static_cast<Mascot>(mi));
        for (const draw::Pt p : {a.hat, a.hold, a.mouth, a.belly, a.hand_l, a.hand_r}) {
            CHECK(p.x >= 0); CHECK(p.x <= 240);
            CHECK(p.y >= 0); CHECK(p.y <= 240);
        }
        CHECK(a.hat.y < 96);  // above the eyes (all of them at y 97..106)
        CHECK(a.hat.y < a.mouth.y);
        CHECK(a.mouth.y < a.belly.y);
        CHECK(a.belly.y < a.feet_y);
        CHECK(a.feet_y <= 200);
        CHECK(a.hat_w >= 20); CHECK(a.hat_w <= 80);
        CHECK(a.hand_l.x < a.hand_r.x);
    }
}

TEST_CASE("every visit caption fits the round screen, treat names are never missing") {
    for (int mi = 0; mi < kMascotCount; ++mi)
        for (int ai = 0; ai < kActionCount; ++ai)
            for (int flags = 0; flags < 8; ++flags)
                for (const int hour : {-1, 3, 12, 22}) {
                    Reaction r;
                    r.action = static_cast<Action>(ai);
                    r.too_full = flags & 1; r.new_gift = flags & 2; r.unbox = flags & 4;
                    const char* w = visit_word(static_cast<Mascot>(mi), r, hour);
                    CHECK(w != nullptr);
                    if (!w) continue;
                    CAPTURE(w);
                    CHECK(w[0] != 0);
                    CHECK(fits(w));
                }
    for (int lvl = 0; lvl < kLevels; ++lvl) CHECK(fits((std::string(level_name(lvl)) + "!").c_str()));
    CHECK(fits("YOU'RE BACK!"));
    CHECK(fits("WHAT'S INSIDE?"));
    CHECK(fits("OPEN WINDOW"));
    CHECK(text_width("+12# +20C", 2) <= 180);
    for (int mi = 0; mi < kMascotCount; ++mi)
        for (int i = -1; i <= kTreatCount; ++i) {
            const char* t = treat_label(static_cast<Mascot>(mi), i);
            CHECK(t != nullptr);
            if (t) CHECK(t[0] != 0);
        }
    CHECK(std::strcmp(treat_label(Mascot::Squirrel, 0), "ACORN") == 0);
    CHECK(std::strcmp(treat_label(Mascot::Bunny, 0), "CARROT") == 0);
    Reaction pet;
    pet.action = Action::Pet;
    CHECK(std::strcmp(visit_word(Mascot::Squirrel, pet, 12), "SNUGGLE!") == 0);
    CHECK(std::strcmp(visit_word(Mascot::Cat, pet, 12), "PURRR") == 0);
    Reaction night;
    night.action = Action::GoodNight;
    CHECK(std::strcmp(visit_word(Mascot::Bunny, night, 12), "NAP TIME") == 0);
    CHECK(std::strcmp(visit_word(Mascot::Bunny, night, 22), "NIGHT NIGHT") == 0);
    CHECK(std::strcmp(visit_word(Mascot::Bunny, night, 4), "NIGHT NIGHT") == 0);
}

TEST_CASE("the new mascots react in their own scene: no squirrel fur, the same frame twice") {
    const gfx::Rgb565be fur = draw::hex(0xE0873A), fur_dark = draw::hex(0xB0602A);
    std::vector<gfx::Rgb565be> a(240 * 240), b(240 * 240), air(240 * 240);
    for (int mi = 1; mi < kMascotCount; ++mi)
        for (int ai = 0; ai < kActionCount; ++ai) {
            const auto act = static_cast<Action>(ai);
            const int items = act == Action::Feed ? kTreatCount : act == Action::Gift ? kGiftCount : 1;
            for (int item = 0; item < items; ++item)
                for (const float k : {0.05f, 0.18f, 0.5f, 0.92f}) {
                    CAPTURE(mi); CAPTURE(ai); CAPTURE(item); CAPTURE(k);
                    Inputs in = visit_inputs(static_cast<Mascot>(mi), act, item);
                    in.react.k = k;
                    render_page({a}, Page::Clock, in);
                    render_page({b}, Page::Clock, in);
                    CHECK(a == b);
                    int squirrel = 0;
                    for (const auto px : a) squirrel += px == fur || px == fur_dark;
                    CHECK(squirrel == 0);
                    render_page({air}, Page::Air, in);  // the pinned page does not matter
                    CHECK(air == a);
                }
        }
    // the squirrel still has its own reaction on the air page
    Inputs sq = visit_inputs(Mascot::Squirrel, Action::Feed);
    sq.react.k = 0.5f;
    render_page({a}, Page::Air, sq);
    int squirrel = 0;
    for (const auto px : a) squirrel += px == fur;
    CHECK(squirrel > 100);
}

TEST_CASE("during the air alarm the clock page shows the alarm, not the visit") {
    // dim red pixels at the top (the alarm background: hue 0..15 at value ~70/255)
    auto red = [](const std::vector<gfx::Rgb565be>& f) {
        int n = 0;
        for (int y = 0; y < 60; ++y)
            for (int x = 60; x < 180; ++x) {
                const auto px = f[static_cast<std::size_t>(y) * 240 + static_cast<std::size_t>(x)];
                const unsigned v = static_cast<std::uint16_t>((px << 8) | (px >> 8));
                const unsigned r = (v >> 11) & 31, g = (v >> 5) & 63, bl = v & 31;
                n += r >= 6 && g <= r && bl == 0;
            }
        return n;
    };
    std::vector<gfx::Rgb565be> frame(240 * 240), home(240 * 240);
    for (int mi = 1; mi < kMascotCount; ++mi) {
        CAPTURE(mi);
        Inputs in = visit_inputs(static_cast<Mascot>(mi), Action::Feed);
        in.react.k = 0.5f;
        in.quality = {22, sensor::Level::Poor};
        in.alert = true;
        render_page({frame}, Page::Clock, in);
        render_mascot_home({home}, in);
        CHECK(frame == home);
        CHECK(red(frame) > 1000);
        // once acked, the visit plays
        in.alert = false;
        render_page({frame}, Page::Clock, in);
        CHECK(frame != home);
        render_mascot_home({home}, in);  // and the calm home page is not red there
        CHECK(red(home) < 100);
    }
}

TEST_CASE("the visit fades in over the first 0.3 s") {
    std::vector<gfx::Rgb565be> a(240 * 240), b(240 * 240);
    Inputs in = visit_inputs(Mascot::Bunny, Action::Pet);
    in.react.k = 0;
    render_page({a}, Page::Clock, in);
    int lit = 0;
    for (const auto px : a) lit += px != 0;
    CHECK(lit == 0);
    in.react.k = 0.1f;
    render_page({b}, Page::Clock, in);
    CHECK(a != b);
}
