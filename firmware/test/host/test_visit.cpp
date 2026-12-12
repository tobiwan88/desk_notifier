#include "doctest.h"
#include "screen/core/visit.hpp"
#include "screen/core/pages.hpp"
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
