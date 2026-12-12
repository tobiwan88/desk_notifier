// screen: a visit from the phone or the pet page to one of the new mascots (bunny, stag, lucky cat, penguin), drawn
// in the mascot's own outdoor scene. The squirrel keeps screen/core/friend_view. Pure C++.
//
// A visit plays in four phases over reaction_ms(action), progress k 0..1 (visit_beat):
//   Notice 0..0.10   the animal looks up ("!", or YOU'RE BACK / the new level)
//   Receive ..0.25   the thing the owner brings flies in from the top left, the animal takes it
//   Enjoy ..0.85     a loop that fits the animal
//   Thanks ..1       it looks at the viewer, hearts, "+N# +Nc"
// render_mascot_visit draws the scene, the labels and the shared parts; each animal adds its pose and props in
// visit_<animal>.cpp, called once before the animal is drawn (front = false: set the pose in `look`, draw what is
// behind it) and once after (front = true: what it holds, hats, hearts of its own).
#pragma once

#include <cstdint>
#include <optional>

#include "screen/core/bond.hpp"
#include "screen/core/font.hpp"
#include "screen/core/mascot.hpp"
#include "screen/core/mascot_view.hpp"

namespace screen {

struct Inputs;

enum class Phase : std::uint8_t { Notice, Receive, Enjoy, Thanks };
struct Beat {
    Phase phase;
    float e;  // 0..1 within the phase
};
inline constexpr float kNoticeEnd = 0.10f, kReceiveEnd = 0.25f, kEnjoyEnd = 0.85f;
[[nodiscard]] Beat visit_beat(float k) noexcept;

// The reaction's clock on the device: when it started, how long it runs, held back while the air alarm is on.
// All times in ms (monotonic, wrap-safe). Pure, host-tested; the render task owns one.
struct ReactClock {
    static constexpr std::uint32_t kExtendMs = 4000;        // a re-tap of the same action adds this much Enjoy
    static constexpr std::uint32_t kMaxWaitMs = 15u * 60000u;  // held longer than this (alarm not acked): dropped

    void start(std::uint32_t now, std::uint32_t dur_ms) noexcept;
    // Call every frame while the air alarm is on: the reaction does not advance, and is dropped after kMaxWaitMs.
    void hold(std::uint32_t now) noexcept;
    // The alarm is over (acked): the reaction carries on where it was.
    void resume(std::uint32_t now) noexcept;
    // The device button during a reaction ("wave back"): jumps to Thanks (no effect once there).
    void skip_to_thanks(std::uint32_t now) noexcept;
    // The same action again while it runs: start moves 4 s later, at most back to the beginning.
    void extend(std::uint32_t now) noexcept;
    void stop() noexcept { active_ = false; held_ = false; }
    // Progress 0..1 while it plays; nullopt when idle, finished or held.
    [[nodiscard]] std::optional<float> progress(std::uint32_t now) const noexcept;
    [[nodiscard]] bool active() const noexcept { return active_; }
    [[nodiscard]] bool held() const noexcept { return held_; }

private:
    std::uint32_t start_ = 0, dur_ = 0, held_since_ = 0, held_elapsed_ = 0;
    bool active_ = false, held_ = false;
};

// The first caption line for a reaction: the species' own word ("SNUGGLE!", "HEHE", "PURRR", "HAPPY FEET", ...).
// GoodNight between 05 and 18 h is a nap ("NAP TIME"). Also used by the squirrel's friend_view. Never null.
[[nodiscard]] const char* visit_word(Mascot m, const Reaction& r, int hour) noexcept;
// What Feed brings, by species (treat index 0..2 as stored, e.g. bunny: CARROT, CLOVER, STRAWBERRY). Never null.
[[nodiscard]] const char* treat_label(Mascot m, int i) noexcept;

// What each animal's visit function gets: the frame, the inputs (in.react has the reaction and k), the beat, where
// the animal is drawn ((cx, cy) = design point (120, 120), scale s; see draw_mascot) and the time.
struct VisitCtx {
    const Canvas& cv;
    const Inputs& in;
    Beat b;
    float cx, cy, s;
    std::uint32_t t;
    float X(float x) const noexcept { return cx + (x - 120.0f) * s; }  // design units to the screen
    float Y(float y) const noexcept { return cy + (y - 120.0f) * s; }
};
inline constexpr float kVisitCx = 120, kVisitCy = 104, kVisitScale = 0.72f;

// The visit page of the new mascots (in.react.active, in.mascot != Squirrel).
void render_mascot_visit(const Canvas& cv, const Inputs& in) noexcept;

// One per animal, one file each (visit_<animal>.cpp). front = false: before the animal is drawn (set the pose in
// `look`, draw what goes behind it); front = true: after it (props in front).
void visit_bunny(const VisitCtx& ctx, MascotLook& look, bool front) noexcept;
void visit_stag(const VisitCtx& ctx, MascotLook& look, bool front) noexcept;
void visit_cat(const VisitCtx& ctx, MascotLook& look, bool front) noexcept;
void visit_penguin(const VisitCtx& ctx, MascotLook& look, bool front) noexcept;

}  // namespace screen
