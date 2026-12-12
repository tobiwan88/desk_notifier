// screen: the render task. Draws the rotating pages (CONFIG_DESK_FPS frames per second) into a PSRAM frame buffer and pushes it.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "engine/core/types.hpp"
#include "screen/core/pages.hpp"
#include "screen/core/shop.hpp"

namespace screen {

struct Stats {
    std::uint32_t frame_us_avg = 0, frame_us_max = 0;
    std::uint32_t frames = 0;
    std::uint32_t render_us_avg = 0, blit_us_avg = 0;  // the frame time split: drawing into the frame buffer, pushing it to the panel
    bool alert = false;
    bool snoozed = false;
};

[[nodiscard]] std::expected<void, engine::Err> start() noexcept;
void bench() noexcept;  // logs the render time of fixed scenes (console `bench`)
void show_pair_code(std::uint32_t code) noexcept;  // Bluetooth passkey over every page for 60 s, 0 clears it
void ack() noexcept;   // button or POST /api/ack: snoozes the fresh-air alert
Stats stats() noexcept;
const char* pet_species() noexcept;
const char* pet_treat(int i) noexcept;  // what Feed brings for treat index 0..2 on this desk's species (CARROT, APPLE, ...)
std::string visit(std::string_view command);
void show_page(Page p) noexcept;  // fade to this page (it then rotates on as usual)
void next_page() noexcept;
Page page() noexcept;             // the page on screen now

// The pet page: a visit from the owner. Returns the reaction (the air page shows it) and updates the friendship;
// nothing while the time is not known yet.
struct PetResult {
    Reaction reaction{};
    Bond bond{};
    bool later = false;  // the air alarm is on: counted, but the reaction waits for the ack
};
std::optional<PetResult> pet(Action a, int item) noexcept;
struct PetStatus {
    Bond bond{};
    char name[12] = "";
    bool time_valid = false;
};
PetStatus pet_status() noexcept;
void set_pet_name(std::string_view name) noexcept;  // up to 11 letters, stored upper case; empty clears it

// The shop: today's six items, and buying one (the air page shows it being unwrapped).
struct ShopStatus {
    Bond bond{};
    int offer[kOfferSize] = {};
    int offer_count = 0;
    Look look{};
    bool time_valid = false;
};
ShopStatus shop_status() noexcept;
std::optional<BuyResult> shop_buy(int item) noexcept;  // nothing while the time is not known

}  // namespace screen
