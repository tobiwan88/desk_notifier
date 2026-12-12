// The stag's visit (screen/core/visit_stag.cpp): poses per phase, anchors, every action draws.
#include <vector>

#include "doctest.h"
#include "screen/core/pages.hpp"
#include "screen/core/visit_view.hpp"

using namespace screen;

namespace {

// The pose visit_stag sets (the back pass) for an action at progress k.
MascotLook pose_at(Action a, float k, bool too_full = false, std::uint32_t t = 5000) {
    static std::vector<gfx::Rgb565be> frame(240 * 240);
    Inputs in;
    in.mascot = Mascot::Stag;
    in.react.active = true;
    in.react.r.action = a;
    in.react.r.too_full = too_full;
    in.react.k = k;
    in.t_ms = t;
    const VisitCtx ctx{{frame}, in, visit_beat(k), kVisitCx, kVisitCy, kVisitScale, t};
    MascotLook l;
    l.who = Mascot::Stag;
    visit_stag(ctx, l, false);
    return l;
}

}  // namespace

TEST_CASE("the stag's visit renders every action halfway through") {
    std::vector<gfx::Rgb565be> frame(240 * 240), home(240 * 240);
    Inputs in;
    in.mascot = Mascot::Stag;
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

TEST_CASE("the stag has no arms: it never holds, it uses its head") {
    for (int a = 0; a < kActionCount; ++a)
        for (int i = 0; i <= 50; ++i) {
            const MascotLook l = pose_at(static_cast<Action>(a), static_cast<float>(i) / 50.0f);
            CHECK(l.limbs != Limbs::Hold);
            CHECK(l.head_dy >= -8);
            CHECK(l.head_dy <= 28);
            CHECK(l.sway >= -30);
            CHECK(l.sway <= 30);
        }
}

TEST_CASE("stag poses: looks up, eats with a lowered head, sips, headers, waters, lies down") {
    CHECK(pose_at(Action::Pet, 0.05f).head_dy < 0);           // Notice: looks up
    CHECK(pose_at(Action::Pet, 0.05f).limbs == Limbs::Up);    // ears perked
    const MascotLook feed = pose_at(Action::Feed, 0.5f);
    CHECK(feed.head_dy > 0);                                  // head lowered over the treat
    CHECK(feed.chew != 0);                                    // munching
    const MascotLook full = pose_at(Action::Feed, 0.5f, true);
    CHECK(full.cheeks);
    CHECK(full.chew == 0);                                    // too full: does not eat
    CHECK(full.limbs == Limbs::Pat);
    CHECK(pose_at(Action::Coffee, 0.25f + 0.6f * 0.24f).sway > 15);  // leans over to the mug on the right
    CHECK(pose_at(Action::Coffee, 0.25f + 0.6f * 0.24f).head_dy > 10);
    CHECK(pose_at(Action::Play, 0.2501f).head_dy < -4);       // the first header in Enjoy
    CHECK(pose_at(Action::Water, 0.25f + 0.6f * 0.25f).head_dy > 15);  // bows to pour
    const MascotLook night = pose_at(Action::GoodNight, 0.6f);
    CHECK(night.lift < -8);                                   // lying down
    CHECK(night.head_dy > 0);
    CHECK(pose_at(Action::GoodNight, 0.05f).lift == 0);
    CHECK(pose_at(Action::Pet, 0.5f).limbs == Limbs::Pat);    // ears flop while scratched
    CHECK(pose_at(Action::Gift, 0.92f).limbs == Limbs::Wave); // Thanks: an ear wave
}

TEST_CASE("stag anchors: the hat between the antlers, things on the ground") {
    const Anchors a = mascot_anchors(Mascot::Stag);
    CHECK(a.hat_w <= 30);                // the antler roots are 28 apart
    CHECK(a.hat.y < 80);
    CHECK(a.hold.y >= a.feet_y - 10);    // no arms: held things lie in front of the hooves
    CHECK(a.mouth.y > 110);
    CHECK(a.mouth.y < 125);
}

TEST_CASE("the stag's pose changes its drawing; the default pose is the idle stag") {
    std::vector<gfx::Rgb565be> a(240 * 240), b(240 * 240);
    MascotLook l;
    l.who = Mascot::Stag;
    draw_mascot({a}, 120, 120, 1, l, 1000);
    MascotLook z = l;
    z.limbs = Limbs::Hold;  // means nothing to the stag
    draw_mascot({b}, 120, 120, 1, z, 1000);
    CHECK(a == b);
    for (const auto set : {+[](MascotLook& m) { m.head_dy = 10; }, +[](MascotLook& m) { m.sway = 8; },
                           +[](MascotLook& m) { m.chew = 0.5f; }, +[](MascotLook& m) { m.cheeks = true; },
                           +[](MascotLook& m) { m.lift = -10; }, +[](MascotLook& m) { m.limbs = Limbs::Up; }}) {
        std::fill(b.begin(), b.end(), gfx::Rgb565be{0});
        MascotLook m = l;
        set(m);
        draw_mascot({b}, 120, 120, 1, m, 1000);
        CHECK(a != b);
    }
}
