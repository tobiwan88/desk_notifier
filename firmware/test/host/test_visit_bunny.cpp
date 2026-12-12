// The bunny's visit (screen/core/visit_bunny.cpp, the pose in screen/core/mascot_bunny.cpp).
#include <algorithm>
#include <vector>

#include "doctest.h"
#include "screen/core/draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/visit_view.hpp"

using namespace screen;

namespace {

Inputs bunny_visit(Action a, int item = 0) {
    Inputs in;
    in.time_valid = true; in.year = 2026; in.month = 10; in.day = 14; in.weekday = 3; in.hour = 11; in.minute = 20;
    in.sensor_ok = true; in.reading = {22.4f, 46, 1013, 90000, true};
    in.weather_ok = true; in.weather = {12.4f, true, 3, weather::Sky::Cloudy, 15.2f, 6.1f, 20};
    in.mascot = Mascot::Bunny;
    in.profile = default_profile(Mascot::Bunny);
    in.react.active = true;
    in.react.r.action = a;
    in.react.r.item = item;
    in.t_ms = 100000;
    return in;
}

// the pose visit_bunny sets at progress k and time t (the front = false call of render_mascot_visit)
MascotLook pose_at(Inputs in, float k, std::uint32_t t) {
    static std::vector<gfx::Rgb565be> fb(240 * 240);
    const Canvas cv{fb};
    in.react.k = k;
    in.t_ms = t;
    MascotLook l;
    l.who = Mascot::Bunny;
    const VisitCtx ctx{cv, in, visit_beat(k), kVisitCx, kVisitCy, kVisitScale, t};
    visit_bunny(ctx, l, false);
    return l;
}

// min and max of a pose value over the Enjoy phase (k 0.25..0.85), sampled every 50 ms of a 12 s visit
template <class F>
std::pair<float, float> over_enjoy(const Inputs& in, F get) {
    float lo = 1e9f, hi = -1e9f;
    for (float k = 0.26f; k < 0.84f; k += 1.0f / 240) {
        const float v = get(pose_at(in, k, 100000u + static_cast<std::uint32_t>(k * 12000)));
        lo = std::min(lo, v);
        hi = std::max(hi, v);
    }
    return {lo, hi};
}

// carrot-orange pixels (the fill and its edges, not the outline)
int orange(const std::vector<gfx::Rgb565be>& f) {
    return static_cast<int>(std::count_if(f.begin(), f.end(), [](gfx::Rgb565be v) {
        const unsigned x = ((static_cast<unsigned>(v) << 8) | (static_cast<unsigned>(v) >> 8)) & 0xFFFFu;
        const unsigned r = x >> 11, g = (x >> 5) & 63, b = x & 31;
        return r >= 28 && g >= 30 && g <= 40 && b >= 8 && b <= 12;
    }));
}

}  // namespace

TEST_CASE("the bunny's visit renders every action halfway through") {
    std::vector<gfx::Rgb565be> frame(240 * 240), home(240 * 240);
    Inputs in;
    in.mascot = Mascot::Bunny;
    in.react.active = true;
    in.react.k = 0.5f;
    in.t_ms = 5000;
    render_mascot_home({home}, in);
    for (int a = 0; a < kActionCount; ++a) {
        in.react.r.action = static_cast<Action>(a);
        render_page({frame}, Page::Clock, in);
        CHECK(frame != home);
    }
}

TEST_CASE("bunny anchors: hat between the ears above the eyes, hold under the mouth, feet on the ground") {
    const Anchors a = mascot_anchors(Mascot::Bunny);
    CHECK(a.hat.y < 100);                         // the eyes are at y 100
    CHECK(a.hat.x > 108); CHECK(a.hat.x < 134);   // between the ear roots
    CHECK(a.hat_w >= 30); CHECK(a.hat_w <= 50);
    CHECK(a.mouth.y > 116); CHECK(a.mouth.y < 130);
    CHECK(a.hold.y > a.mouth.y); CHECK(a.hold.y < a.belly.y);
    CHECK(a.hold.x == doctest::Approx(120));
    CHECK(a.feet_y == doctest::Approx(196));     // the soles: feet at y 190, 6 high
    CHECK(a.hand_l.x < a.hand_r.x);
    for (const draw::Pt p : {a.hat, a.hold, a.mouth, a.belly, a.hand_l, a.hand_r}) {  // on the round screen
        const float x = kVisitCx + (p.x - 120) * kVisitScale, y = kVisitCy + (p.y - 120) * kVisitScale;
        CHECK((x - 120) * (x - 120) + (y - 120) * (y - 120) < 110.0f * 110.0f);
    }
}

TEST_CASE("bunny visit: looks up on Notice, waves on Thanks (asleep at GoodNight)") {
    for (int ai = 0; ai < kActionCount; ++ai) {
        const auto act = static_cast<Action>(ai);
        CAPTURE(ai);
        const Inputs in = bunny_visit(act);
        CHECK(pose_at(in, 0.08f, 101000).head_dy < -2);
        const MascotLook thanks = pose_at(in, 0.93f, 111000);
        if (act == Action::GoodNight) {
            CHECK(thanks.limbs == Limbs::Rest);
            CHECK(thanks.head_dy > 4);
        } else {
            CHECK(thanks.limbs == Limbs::Wave);
        }
    }
}

TEST_CASE("bunny feed: holds the treat, dips its head to bite, chews with full cheeks") {
    const Inputs in = bunny_visit(Action::Feed);
    CHECK(pose_at(in, 0.12f, 101400).limbs == Limbs::Rest);  // the treat is still on its way
    CHECK(pose_at(in, 0.23f, 102800).limbs == Limbs::Hold);  // caught
    CHECK(pose_at(in, 0.5f, 106000).limbs == Limbs::Hold);
    const auto dy = over_enjoy(in, [](const MascotLook& l) { return l.head_dy; });
    CHECK(dy.first == doctest::Approx(0).epsilon(0.01));
    CHECK(dy.second > 2.5f);
    const auto chew = over_enjoy(in, [](const MascotLook& l) { return l.chew; });
    CHECK(chew.first < -0.8f);
    CHECK(chew.second > 0.8f);
    CHECK(over_enjoy(in, [](const MascotLook& l) { return l.cheeks ? 1.0f : 0.0f; }).second == 1.0f);
    CHECK_FALSE(pose_at(in, 0.93f, 111000).cheeks);

    // too full: no chewing, it pats its belly
    Inputs full = in;
    full.react.r.too_full = true;
    CHECK(pose_at(full, 0.5f, 106000).limbs == Limbs::Pat);
    CHECK(over_enjoy(full, [](const MascotLook& l) { return std::fabs(l.chew); }).second == 0.0f);
}

TEST_CASE("bunny feed: the carrot gets shorter in three bites, then it is gone") {
    std::vector<gfx::Rgb565be> f(240 * 240);
    int last = 1 << 30;
    for (const float e : {0.1f, 0.4f, 0.75f}) {  // after 0, 1 and 2 bites (at e = 0.14, 0.47, 0.81)
        Inputs in = bunny_visit(Action::Feed, 0);
        in.react.k = kReceiveEnd + e * (kEnjoyEnd - kReceiveEnd);
        render_page({f}, Page::Clock, in);
        const int n = orange(f);
        CAPTURE(e);
        CHECK(n > 20);
        CHECK(n < last);
        last = n;
    }
    Inputs in = bunny_visit(Action::Feed, 0);
    in.react.k = 0.95f;
    render_page({f}, Page::Clock, in);
    CHECK(orange(f) == 0);
}

TEST_CASE("bunny party and play: hops with a squash on landing, jumps over the ball") {
    const Inputs party = bunny_visit(Action::Party);
    CHECK(over_enjoy(party, [](const MascotLook& l) { return l.lift; }).second > 12);
    CHECK(over_enjoy(party, [](const MascotLook& l) { return l.head_dy; }).second > 5);  // 33 -> ~29.5 high
    CHECK(pose_at(party, 0.5f, 106000).limbs == Limbs::Up);
    const Inputs play = bunny_visit(Action::Play);
    CHECK(over_enjoy(play, [](const MascotLook& l) { return l.lift; }).second > 20);
    const auto sway = over_enjoy(play, [](const MascotLook& l) { return l.sway; });
    CHECK(sway.first < -3); CHECK(sway.second > 3);  // the binky twist, both ways
}

TEST_CASE("bunny pet, water, goodnight, gift: the head and the ears tell it") {
    const auto pet = over_enjoy(bunny_visit(Action::Pet), [](const MascotLook& l) { return l.head_dy; });
    CHECK(pet.first > 3);  // leans into the hand all along: ears laid back (4 deg per unit)
    CHECK(over_enjoy(bunny_visit(Action::Pet), [](const MascotLook& l) { return std::fabs(l.chew); }).second > 0.3f);  // nose
    CHECK(over_enjoy(bunny_visit(Action::Water), [](const MascotLook& l) { return l.sway; }).second < -3);  // leans to the bed
    CHECK(pose_at(bunny_visit(Action::Water), 0.5f, 106000).limbs == Limbs::Hold);
    CHECK(pose_at(bunny_visit(Action::GoodNight), 0.7f, 108400).head_dy > 4);  // sunk into sleep, ears droop
    CHECK(pose_at(bunny_visit(Action::Gift), 0.3f, 103600).head_dy > 0);       // looks at it
    CHECK(pose_at(bunny_visit(Action::Gift), 0.7f, 108400).head_dy < -2);      // shows it, ears up
}

TEST_CASE("the bunny drawing: every pose field changes the picture, the default does not") {
    std::vector<gfx::Rgb565be> base(240 * 240), f(240 * 240);
    MascotLook l;
    l.who = Mascot::Bunny;
    l.face = Face::Happy;
    draw_mascot({base}, 120, 104, 0.72f, l, 0);
    auto differs = [&](auto change) {
        std::fill(f.begin(), f.end(), gfx::Rgb565be{0});
        MascotLook m = l;
        change(m);
        draw_mascot({f}, 120, 104, 0.72f, m, 0);
        return f != base;
    };
    CHECK_FALSE(differs([](MascotLook&) {}));
    CHECK(differs([](MascotLook& m) { m.head_dy = 4; }));
    CHECK(differs([](MascotLook& m) { m.sway = 3; }));
    CHECK(differs([](MascotLook& m) { m.chew = 1; }));
    CHECK(differs([](MascotLook& m) { m.cheeks = true; }));
    for (const Limbs li : {Limbs::Hold, Limbs::Up, Limbs::Wave, Limbs::Pat}) CHECK(differs([&](MascotLook& m) { m.limbs = li; }));
}
