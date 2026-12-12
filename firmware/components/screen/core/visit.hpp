#pragma once

#include <string>
#include "screen/core/shop.hpp"

namespace screen {
// One command per write. Item numbers in the response are the stable NVS inventory bit positions.
struct Visit {
    enum class Kind { Read, Name, Act, Buy } kind = Kind::Read;
    Action action = Action::Pet;
    int item = 0;
    std::string_view name{};
};
std::optional<Visit> parse_visit(std::string_view command) noexcept;
// `later`: the air alarm is on, the visit counted (hearts, coins) but the animal reacts only after the ack ("later":1).
// The reply stays within one ATT long read (480 bytes), see test_visit.cpp.
std::string visit_json(const Bond& b, const char* name, bool time_valid, const Look& look,
                       const int* offer, int count, const char* result, const Reaction& reaction, bool later = false);

// A visit that comes while a reaction is on screen: the same action (and the same treat or gift) again keeps it
// going (ReactClock::extend) and adds up what it brought; anything else starts a new reaction. Shop unboxing never
// counts as the same.
[[nodiscard]] bool same_visit(const Reaction& shown, const Reaction& again) noexcept;
// What the screen shows after a repeat: the gains of both, the flags of either.
[[nodiscard]] Reaction merge_reaction(const Reaction& shown, const Reaction& again) noexcept;
}  // namespace screen
