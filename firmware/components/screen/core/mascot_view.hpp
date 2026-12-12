// screen: drawing the new mascots (bunny, stag, lucky cat, penguin, and the cat's small black dog), and their
// two pages: the home page (clock + air) and the day page. Pure C++.
#pragma once

#include <cstdint>

#include "screen/core/draw.hpp"
#include "screen/core/font.hpp"
#include "screen/core/mascot.hpp"
#include "screen/core/squirrel.hpp"
#include "weather/core/forecast.hpp"

namespace screen {

struct Inputs;

// How the face looks. Mood maps to one (face_for); the day scenes pick their own.
enum class Face : std::uint8_t { Open, Happy, Half, Worried, Asleep };
[[nodiscard]] Face face_for(Mood m) noexcept;

// What it wears for the weather outside: a knitted hat and scarf below kColdC, its summer thing from kHotC
// (bunny: straw hat, stag: sunglasses, cat: paper fan, penguin: ice lolly).
struct Wear {
    bool hat = false, scarf = false, summer = false;
};
[[nodiscard]] Wear wear_for(bool weather_ok, const weather::Forecast& w) noexcept;

// What the front paws (flippers, the cat's lower paw) do. Rest = the normal drawing. The stag has no arms and
// shows Hold/Pat with its head instead. Up = both raised (cheering), Wave = one waving, Pat = patting the belly.
enum class Limbs : std::uint8_t { Rest, Hold, Up, Wave, Pat };

struct MascotLook {
    Mascot who = Mascot::Bunny;
    Face face = Face::Open;
    Wear wear{};
    Coat coat = Coat::Calico;  // the cat only
    bool wave = false;         // the cat's raised paw beckons
    bool blink = true;         // open eyes blink now and then
    bool glasses = false;      // reading glasses (penguin)
    bool glasses_up = false;   // pushed up on the forehead
    // the pose during a visit (screen/core/visit_view); all zero = the normal drawing. Each animal's drawing
    // (mascot_<animal>.cpp) interprets them, in design units.
    Limbs limbs = Limbs::Rest;
    float head_dy = 0;         // head lowered (+) or raised (-)
    float sway = 0;            // body leans/waddles sideways (+ right)
    float chew = 0;            // -1..1, the mouth moving while it eats
    bool cheeks = false;       // full cheeks
    float lift = 0;            // the whole animal up (+), e.g. a hop; applied by render_mascot_visit
};

// Where things sit on each animal, in design units (see draw_mascot): the middle of a hat brim and its width,
// where held things go, the mouth, the middle of the belly, the bottom of the feet, the two front paws at rest.
struct Anchors {
    draw::Pt hat;
    float hat_w;
    draw::Pt hold;
    draw::Pt mouth;
    draw::Pt belly;
    float feet_y;
    draw::Pt hand_l, hand_r;
};
[[nodiscard]] Anchors mascot_anchors(Mascot m) noexcept;

// Draws the mascot. The design is 240 units tall with the head at (120, 104) and the body at (120, 158);
// (cx, cy) is where the design point (120, 120) lands on screen, `s` the scale.
void draw_mascot(const Canvas& cv, float cx, float cy, float s, const MascotLook& l, std::uint32_t t) noexcept;

// The cat's small black dog. (x, y) is the middle of its body, `face` +1 looks right, -1 left.
enum class DogPose : std::uint8_t { Stand, Sit, Sleep };
void draw_dog(const Canvas& cv, float x, float y, float s, float face, DogPose pose, std::uint32_t t) noexcept;

// The pages of the new mascots (Inputs::mascot != Squirrel).
void render_mascot_home(const Canvas& cv, const Inputs& in) noexcept;  // clock, temperatures, air level, the mascot peeking in
void render_mascot_day(const Canvas& cv, const Inputs& in) noexcept;   // the mascot's day (screen/core/routine)

// The outdoor scene of the day page: the real sky (or a plain day/night gradient), a hill, snow on snowy days.
void mascot_outdoor(const Canvas& cv, const Inputs& in, std::uint32_t t) noexcept;

}  // namespace screen
