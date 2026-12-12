// The penguin's visit (screen/core/visit_penguin.cpp) and its visit pose (screen/core/mascot_penguin.cpp).
#include <vector>

#include "doctest.h"
#include "screen/core/draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/visit_view.hpp"

using namespace screen;

namespace {

constexpr std::uint32_t kBack = 0x2B3145, kFront = 0xF5F7FA, kInk = 0x1C2030;

// The pose the penguin's visit sets at progress k (front = false only, as render_mascot_visit calls it first).
MascotLook pose_at(Action a, float k, bool too_full = false, std::uint32_t t = 5000) {
    std::vector<gfx::Rgb565be> frame(240 * 240);
    Inputs in;
    in.mascot = Mascot::Penguin;
    in.react.active = true;
    in.react.k = k;
    in.react.r.action = a;
    in.react.r.too_full = too_full;
    in.react.r.new_gift = true;
    const Canvas cv{frame};
    const VisitCtx ctx{cv, in, visit_beat(k), kVisitCx, kVisitCy, kVisitScale, t};
    MascotLook l;
    l.who = Mascot::Penguin;
    visit_penguin(ctx, l, false);
    return l;
}

// The penguin alone at scale 1 (design units = pixels), on black.
std::vector<gfx::Rgb565be> drawn(const MascotLook& l) {
    std::vector<gfx::Rgb565be> f(240 * 240, gfx::Rgb565be{0});
    draw_mascot({f}, 120, 120, 1.0f, l, 0);
    return f;
}
gfx::Rgb565be px(const std::vector<gfx::Rgb565be>& f, int x, int y) { return f[static_cast<std::size_t>(y) * 240 + static_cast<std::size_t>(x)]; }

}  // namespace

TEST_CASE("the penguin's visit renders every action halfway through") {
    std::vector<gfx::Rgb565be> frame(240 * 240), home(240 * 240);
    screen::Inputs in;
    in.mascot = screen::Mascot::Penguin;
    in.react.active = true;
    in.react.k = 0.5f;
    in.t_ms = 5000;
    screen::render_mascot_home({home}, in);
    for (int a = 0; a < screen::kActionCount; ++a) {
        in.react.r.action = static_cast<screen::Action>(a);
        screen::render_page({frame}, screen::Page::Clock, in);
        CHECK(frame != home);
    }
}

TEST_CASE("the penguin's pose fields change its drawing: flippers, head, full belly") {
    MascotLook rest;
    rest.who = Mascot::Penguin;
    rest.blink = false;
    const auto r = drawn(rest);
    // Hold: the left flipper crosses the belly
    MascotLook hold = rest;
    hold.limbs = Limbs::Hold;
    CHECK(px(r, 107, 142) == draw::hex(kFront));
    CHECK(px(drawn(hold), 107, 142) == draw::hex(kBack));
    // Up: the flippers are raised beside the head
    MascotLook up = rest;
    up.limbs = Limbs::Up;
    CHECK(px(r, 61, 111) == gfx::Rgb565be{0});
    CHECK(px(drawn(up), 61, 111) == draw::hex(kBack));
    // head_dy < 0: the eyes move up
    MascotLook look_up = rest;
    look_up.head_dy = -6;
    CHECK(px(r, 107, 100) == draw::hex(kFront));
    CHECK(px(drawn(look_up), 107, 100) == draw::hex(kInk));
    // cheeks (too full): a round white belly down to the feet
    MascotLook full = rest;
    full.cheeks = true;
    CHECK(px(r, 120, 188) == draw::hex(kBack));
    CHECK(px(drawn(full), 120, 188) == draw::hex(kFront));
    // chew opens the beak: dark inside where the beak was orange
    MascotLook gulp = rest;
    gulp.chew = 1;
    CHECK(px(drawn(gulp), 120, 120) != px(r, 120, 120));
    // sway leans it both ways, mirrored about the middle
    MascotLook left = rest, right = rest;
    left.sway = -6;
    right.sway = 6;
    CHECK(drawn(left) != r);
    CHECK(px(r, 148, 82) == gfx::Rgb565be{0});  // just beside the crown
    CHECK(px(drawn(right), 148, 82) == draw::hex(kBack));
    CHECK(px(drawn(left), 148, 82) == gfx::Rgb565be{0});
    CHECK(px(r, 92, 82) == gfx::Rgb565be{0});
    CHECK(px(drawn(left), 92, 82) == draw::hex(kBack));
}

TEST_CASE("the penguin catches its fish with the beak, then flaps") {
    // Receive: head up, flapping, the beak opens before the catch
    const MascotLook rec = pose_at(Action::Feed, 0.18f);
    CHECK(visit_beat(0.18f).phase == Phase::Receive);
    CHECK(rec.head_dy < 0);
    CHECK(rec.chew > 0.5f);
    CHECK(rec.limbs == Limbs::Up);
    CHECK_FALSE(rec.cheeks);
    // halfway (Enjoy): it swallowed and is happy, flaps and hops some time in the second half
    CHECK(pose_at(Action::Feed, 0.3f).head_dy < 0);  // head back to gulp
    CHECK(pose_at(Action::Feed, 0.5f).head_dy <= 0);
    bool hopped = false, flapped = false;
    for (float k = 0.55f; k < 0.85f; k += 0.01f) {
        const MascotLook l = pose_at(Action::Feed, k);
        hopped |= l.lift > 2;
        flapped |= l.limbs == Limbs::Up;
    }
    CHECK(hopped);
    CHECK(flapped);
    CHECK(pose_at(Action::Feed, 0.95f).limbs == Limbs::Wave);  // thanks
    // too full: round belly, pats it
    const MascotLook full = pose_at(Action::Feed, 0.5f, true);
    CHECK(full.cheeks);
    CHECK(full.limbs == Limbs::Pat);
    CHECK(full.lift == 0);
}

TEST_CASE("the penguin's other visits: mug and gift in both flippers, waddle, snowball, can, glasses up") {
    const MascotLook coffee = pose_at(Action::Coffee, 0.5f);
    CHECK(coffee.limbs == Limbs::Hold);
    CHECK(coffee.glasses);
    bool sipped = false;
    for (float k = 0.25f; k < 0.85f; k += 0.01f) sipped |= pose_at(Action::Coffee, k).head_dy > 5;
    CHECK(sipped);

    CHECK(pose_at(Action::Gift, 0.5f).limbs == Limbs::Hold);

    float lo = 0, hi = 0;
    for (float k = 0.25f; k < 0.85f; k += 0.005f) {
        const MascotLook l = pose_at(Action::Party, k);
        lo = std::min(lo, l.sway);
        hi = std::max(hi, l.sway);
    }
    CHECK(lo < -5);
    CHECK(hi > 5);

    int bats = 0;
    for (float k = 0.10f; k < 0.85f; k += 0.005f) bats += pose_at(Action::Play, k).limbs == Limbs::Wave;
    CHECK(bats > 4);

    bool leaned = false;
    for (float k = 0.25f; k < 0.85f; k += 0.01f) leaned |= pose_at(Action::Water, k).sway < -2;  // pours to the left
    CHECK(leaned);

    const MascotLook night = pose_at(Action::GoodNight, 0.5f);
    CHECK(night.glasses);
    CHECK(night.glasses_up);
    CHECK(night.limbs == Limbs::Hold);
    CHECK_FALSE(pose_at(Action::GoodNight, 0.05f).glasses_up);  // still reading when you come

    CHECK(pose_at(Action::Pet, 0.5f).face == Face::Happy);
}

TEST_CASE("the penguin's anchors fit its drawing") {
    const Anchors a = mascot_anchors(Mascot::Penguin);
    CHECK(a.hat.y < 90);          // on the crown, above the eye patches (95..125)
    CHECK(a.hat.y > 70);          // not floating over the head (top at 74)
    CHECK(a.mouth.y > 115);       // the beak, 116..125
    CHECK(a.mouth.y < 126);
    CHECK(a.hold.y > a.mouth.y);  // where the Hold flippers meet, in front of the belly
    CHECK(a.hold.y < a.feet_y);
    CHECK(a.hand_l.x < 80);       // the flipper tips outside the body
    CHECK(a.hand_r.x > 160);
    CHECK(a.feet_y == doctest::Approx(196));
}
