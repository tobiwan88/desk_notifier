#include "doctest.h"
#include "screen/core/visit.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/visit_view.hpp"
#include <vector>

using namespace screen;

TEST_CASE("visit commands have one meaning") {
    CHECK(parse_visit("V1:get").has_value());
    CHECK(parse_visit("V1:name:")->name.empty());
    CHECK(parse_visit("V1:name:HOPPEL")->name == "HOPPEL");
    CHECK(parse_visit("V1:buy:tophat")->item == 0);
    for (int i = 0; i < kActionCount; ++i) {
        auto a = static_cast<Action>(i);
        std::string command = std::string("V1:") + action_name(a);
        if (a == Action::Feed) command += ":berry";
        if (a == Action::Gift) command += ":heart";
        const auto v = parse_visit(command);
        if (!v) { FAIL_CHECK("expected action"); return; }
        CHECK(v->action == a);
        CHECK(v->item == (a == Action::Feed ? 2 : a == Action::Gift ? 5 : 0));
    }
    for (const auto* c : {"", "V1:", "V1:get:", "V1:name:123456789012", "V1:gift", "V1:feed:heart",
                          "V1:play:acorn", "V1:name:a:b", "V1:buy:unknown", "V1:pet:pet", "V2:pet"})
        CHECK_FALSE(parse_visit(c));
}

TEST_CASE("visit reply fits an ATT long read even with a full wardrobe") {
    Bond b;
    b.total = b.coins = b.streak = b.best_streak = 2147483647;
    b.score = 100;
    b.owned_lo = 0x7fffffffu;
    b.gifts = 63;
    b.done = 255;
    Look l;
    l.buddy = 30;
    int offer[] = {14, 15, 16, 17, 18, 19};
    const auto json = visit_json(b, "ABCDEFGHIJK", true, l, offer, 6, "not_today", {});
    CHECK(json.size() <= 480);
    CHECK(json.ends_with("]}"));
    CHECK(json.find("\"wear\":1073741824") != std::string::npos);
    CHECK(json.find("[14,100,0]") != std::string::npos);
    CHECK(json.find("\"later\":0,") != std::string::npos);
    // the worst case with the alarm on and every counter at its limit: still one ATT long read
    Reaction r;
    r.gain = r.coins = 2147483647;
    r.too_full = r.welcome_back = r.level_up = r.new_gift = true;
    const auto later = visit_json(b, "ABCDEFGHIJK", true, l, offer, 6, "not_today", r, true);
    CHECK(later.size() <= 480);
    CHECK(later.find("\"later\":1,") != std::string::npos);
    CHECK(later.ends_with("]}"));
}

TEST_CASE("a visit during the alarm says later") {
    Bond b;
    Look l;
    const auto json = visit_json(b, "", true, l, nullptr, 0, "ok", {}, true);
    CHECK(json.find("\"later\":1,") != std::string::npos);
    CHECK(json.find("\"offer\":[]") != std::string::npos);
}

TEST_CASE("the same visit again extends it, a different one starts a new reaction") {
    Reaction feed;
    feed.action = Action::Feed;
    feed.item = 1;
    feed.gain = 3;
    feed.coins = 1;
    feed.welcome_back = true;
    Reaction again = feed;
    again.gain = 0;
    again.coins = 2;
    again.too_full = true;
    again.welcome_back = false;
    CHECK(same_visit(feed, again));
    again.item = 2;  // another treat
    CHECK_FALSE(same_visit(feed, again));
    again.item = 1;
    again.action = Action::Coffee;
    CHECK_FALSE(same_visit(feed, again));
    Reaction pet1, pet2;
    pet1.action = pet2.action = Action::Pet;
    pet2.item = 7;  // the item only matters for treats and gifts
    CHECK(same_visit(pet1, pet2));
    Reaction box = feed;
    box.unbox = true;
    CHECK_FALSE(same_visit(box, feed));
    CHECK_FALSE(same_visit(feed, box));

    again = feed;
    again.gain = 1;
    again.coins = 2;
    again.too_full = true;
    again.welcome_back = false;
    const auto m = merge_reaction(feed, again);
    CHECK(m.gain == 4);
    CHECK(m.coins == 3);
    CHECK(m.too_full);
    CHECK(m.welcome_back);
    CHECK(m.action == Action::Feed);
}

TEST_CASE("the reaction clock waits for the alarm, a repeat extends it, the button waves") {
    ReactClock c;
    c.start(1000, 12000);
    CHECK(*c.progress(1000 + 6000) == doctest::Approx(0.5f));
    c.extend(1000 + 8000);  // 8 s in: 4 s back
    CHECK(*c.progress(1000 + 8000) == doctest::Approx(4.0f / 12));
    c.hold(10000);  // 1 s after the repeat: 5 s into the reaction
    CHECK(c.held());
    CHECK_FALSE(c.progress(10000).has_value());
    CHECK_FALSE(c.progress(500000).has_value());
    c.resume(500000);
    CHECK(*c.progress(500000) == doctest::Approx(5.0f / 12));
    c.skip_to_thanks(500000);
    CHECK(visit_beat(*c.progress(500000)).phase == Phase::Thanks);
    CHECK_FALSE(c.progress(500000 + 12000).has_value());  // done
    c.start(0, 12000);
    c.hold(100);
    c.hold(100 + ReactClock::kMaxWaitMs + 1);  // never acked: dropped
    CHECK_FALSE(c.active());
}

TEST_CASE("the nap and the treat names per species") {
    Reaction night;
    night.action = Action::GoodNight;
    CHECK(std::string(visit_word(Mascot::Bunny, night, 13)) == "NAP TIME");
    CHECK(std::string(visit_word(Mascot::Bunny, night, 22)) == "NIGHT NIGHT");
    CHECK(std::string(visit_word(Mascot::Cat, night, 4)) == "NIGHT NIGHT");
    CHECK(std::string(visit_word(Mascot::Cat, night, 5)) == "NAP TIME");
    CHECK(std::string(visit_word(Mascot::Cat, night, 18)) == "NIGHT NIGHT");
    CHECK(std::string(treat_label(Mascot::Squirrel, 0)) == "ACORN");
    CHECK(std::string(treat_label(Mascot::Stag, 0)) == "APPLE");
    for (int m = 0; m < kMascotCount; ++m)
        for (int i = 0; i < kTreatCount; ++i) CHECK(std::string(treat_label(static_cast<Mascot>(m), i)).size() <= 12);
}

TEST_CASE("each visitor sees their own mascot react") {
    std::vector<gfx::Rgb565be> frame(240*240), last;
    Inputs in;
    in.react.active = true;
    in.react.k = 0.6f;
    for (int a = 0; a < kActionCount; ++a) {
        in.react.r.action = static_cast<Action>(a);
        for (int m = 0; m < kMascotCount; ++m) {
            in.mascot = static_cast<Mascot>(m);
            render_page(Canvas{frame}, m == 0 ? Page::Air : Page::Clock, in);
            CHECK(frame != last);
            last = frame;
        }
    }
}
