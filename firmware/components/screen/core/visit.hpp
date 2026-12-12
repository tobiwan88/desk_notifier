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
std::string visit_json(const Bond& b, const char* name, bool time_valid, const Look& look,
                       const int* offer, int count, const char* result, const Reaction& reaction);
}  // namespace screen
