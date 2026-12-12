// The cat's visit (screen/core/visit_cat.cpp).
#include <vector>

#include "doctest.h"
#include "screen/core/draw.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/visit_view.hpp"

using namespace screen;

namespace {

Inputs cat_visit(Action a, float k, int item = 0) {
    Inputs in;
    in.mascot = Mascot::Cat;  // time_valid false: the calico coat, so the black dog stands out
    in.react.active = true;
    in.react.r.action = a;
    in.react.r.item = item;
    in.react.k = k;
    in.t_ms = 5000;
    return in;
}

// The pose the cat's visit sets before she is drawn.
MascotLook pose(const Inputs& in) {
    std::vector<gfx::Rgb565be> frame(240 * 240);
    const Canvas cv{frame};
    MascotLook l;
    l.who = Mascot::Cat;
    l.face = Face::Happy;
    const VisitCtx ctx{cv, in, visit_beat(in.react.k), kVisitCx, kVisitCy, kVisitScale, in.t_ms};
    visit_cat(ctx, l, false);
    return l;
}

// Pixels of the dog's black coat in its corner, right of the cat.
int dog_pixels(const std::vector<gfx::Rgb565be>& f) {
    const gfx::Rgb565be dog = draw::hex(0x1E1C22);
    int n = 0;
    for (int y = 110; y < 180; ++y)
        for (int x = 150; x < 215; ++x) n += f[static_cast<std::size_t>(y * 240 + x)] == dog;
    return n;
}

}  // namespace

TEST_CASE("the cat's visit renders every action halfway through") {
    std::vector<gfx::Rgb565be> frame(240 * 240), home(240 * 240);
    Inputs in = cat_visit(Action::Pet, 0.5f);
    render_mascot_home({home}, in);
    for (int a = 0; a < kActionCount; ++a) {
        in.react.r.action = static_cast<Action>(a);
        render_page({frame}, Page::Clock, in);
        CHECK(frame != home);
    }
}

TEST_CASE("the cat's anchors: hat on the crown, hold at the lower paw, the raised paw on the right") {
    const Anchors a = mascot_anchors(Mascot::Cat);
    CHECK(a.hat.y < 72);  // above the head's top (64) less the ears, between them
    CHECK(a.hat.x == doctest::Approx(120));
    CHECK(a.hold.x < 120);  // the lower paw is on her left
    CHECK(a.hold.y > a.mouth.y);
    CHECK(a.hand_r.x > 150);
    CHECK(a.hand_r.y < 110);  // the trademark paw, raised
    CHECK(a.feet_y <= 200);
}

TEST_CASE("the cat's visit poses") {
    SUBCASE("feed: the lower paw holds the treat, lifts it to the mouth, she chews with full cheeks") {
        bool lifted = false, chewed = false;
        for (std::uint32_t t = 0; t < 7200; t += 100) {
            Inputs in = cat_visit(Action::Feed, kReceiveEnd + 0.6f * static_cast<float>(t) / 7200.0f, 0);
            const MascotLook l = pose(in);
            CHECK(l.limbs == Limbs::Hold);
            lifted |= l.head_dy < -1;
            chewed |= l.cheeks && l.chew != 0;
        }
        CHECK(lifted);
        CHECK(chewed);
        CHECK(pose(cat_visit(Action::Feed, 0.95f)).limbs == Limbs::Wave);  // waves back
    }
    SUBCASE("too full: pats a round belly") {
        Inputs in = cat_visit(Action::Feed, 0.7f);
        in.react.r.too_full = true;
        CHECK(pose(in).limbs == Limbs::Pat);
    }
    SUBCASE("good night: asleep, the raised paw sinks (Rest with the head lowered)") {
        const MascotLook l = pose(cat_visit(Action::GoodNight, 0.6f));
        CHECK(l.face == Face::Asleep);
        CHECK(l.limbs == Limbs::Rest);
        CHECK(l.head_dy >= 3);
        CHECK(pose(cat_visit(Action::GoodNight, 0.05f)).chew > 0);  // a yawn first
    }
    SUBCASE("party: beckons fast and hops") {
        float hop = -100;
        for (std::uint32_t t = 0; t < 900; t += 50) {
            Inputs in = cat_visit(Action::Party, 0.5f);
            in.t_ms = 5000 + t;
            const MascotLook l = pose(in);
            CHECK(l.limbs == Limbs::Wave);
            hop = std::max(hop, l.lift);
        }
        CHECK(hop > pose(cat_visit(Action::Pet, 0.5f)).lift + 3);
    }
    SUBCASE("gift: holds it up high with the raised paw") { CHECK(pose(cat_visit(Action::Gift, 0.65f)).limbs == Limbs::Up); }
    SUBCASE("pet: leans into the hand, happy") { CHECK(pose(cat_visit(Action::Pet, 0.5f)).face == Face::Happy); }
    SUBCASE("a new level: both paws up in Notice") {
        Inputs in = cat_visit(Action::Party, 0.05f);
        in.react.r.level_up = true;
        CHECK(pose(in).limbs == Limbs::Up);
    }
}

TEST_CASE("the dog joins the cat's visit") {
    std::vector<gfx::Rgb565be> f(240 * 240);
    render_page({f}, Page::Clock, cat_visit(Action::Feed, 0.7f));  // begging, then the bone
    CHECK(dog_pixels(f) > 150);
    for (const Action a : {Action::Party, Action::Play, Action::GoodNight}) {
        CAPTURE(static_cast<int>(a));
        render_page({f}, Page::Clock, cat_visit(a, 0.5f));
        CHECK(dog_pixels(f) > 100);
    }
    render_page({f}, Page::Clock, cat_visit(Action::Pet, 0.5f));  // petting is hers alone
    CHECK(dog_pixels(f) < 20);
}
