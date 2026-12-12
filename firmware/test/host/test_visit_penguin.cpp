// The penguin's visit (screen/core/visit_penguin.cpp).
#include <vector>

#include "doctest.h"
#include "screen/core/pages.hpp"
#include "screen/core/visit_view.hpp"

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
