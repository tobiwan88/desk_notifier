#include "screen/core/visit.hpp"

#include <algorithm>
#include <cstdio>

namespace screen {
std::optional<Visit> parse_visit(std::string_view command) noexcept {
    if (!command.starts_with("V1:")) return {};
    command.remove_prefix(3);
    if (command == "get") return Visit{};
    const auto sep = command.find(':');
    const auto key = command.substr(0, sep);
    const auto value = sep == command.npos ? std::string_view{} : command.substr(sep + 1);
    if (key == "name" && sep != command.npos && value.size() <= 11 &&
        value.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789- ") == value.npos)
        return Visit{.kind = Visit::Kind::Name, .name = value};
    if (key == "buy") {
        const int i = shop_find(value);
        if (i >= 0) return Visit{.kind = Visit::Kind::Buy, .item = i};
        return {};
    }
    const auto a = action_from_name(key);
    if (!a) return {};
    Visit v{.kind = Visit::Kind::Act, .action = *a};
    if (*a == Action::Feed || *a == Action::Gift) {
        const bool food = *a == Action::Feed;
        for (v.item = 0; v.item < (food ? kTreatCount : kGiftCount); ++v.item)
            if (value == (food ? treat_name(v.item) : gift_name(v.item))) return v;
        return {};
    }
    if (sep != command.npos) return {};
    return v;
}

std::string visit_json(const Bond& b, const char* name, bool time_valid, const Look& look,
                       const int* offer, int count, const char* result, const Reaction& r, bool later) {
    static_assert(kShopItemCount <= 32);
    unsigned wearing = 0;
    for (int i : {look.hat, look.face, look.body, look.place, look.buddy, look.window, look.wall, look.desk})
        if (i >= 0 && i < kShopItemCount) wearing |= 1u << i;
    char buf[400];
    std::snprintf(buf, sizeof buf,
        R"({"name":"%.11s","time":%d,"level":%d,"score":%d,"streak":%d,"best":%d,"visits":%d,"done":%u,"gifts":%u,)"
        R"("coins":%d,"owned":%u,"wear":%u,"result":"%s","gain":%d,"earned":%d,"full":%d,"back":%d,"up":%d,"new":%d,"later":%d,"offer":[)",
        name, time_valid, level(b), b.score, b.streak, b.best_streak, b.total, b.done, b.gifts, b.coins,
        static_cast<unsigned>(b.owned_lo), wearing, result, r.gain, r.coins, r.too_full, r.welcome_back, r.level_up, r.new_gift, later);
    std::string out(buf);
    for (int i = 0; i < count; ++i) {
        const auto& it = shop_item(offer[i]);
        std::snprintf(buf, sizeof buf, "%s[%d,%d,%d]", i ? "," : "", offer[i], it.price, it.season != Season::Any);
        out += buf;
    }
    return out + "]}";
}

bool same_visit(const Reaction& shown, const Reaction& again) noexcept {
    if (shown.unbox || again.unbox || shown.action != again.action) return false;
    const bool has_item = again.action == Action::Feed || again.action == Action::Gift;
    return !has_item || shown.item == again.item;
}

Reaction merge_reaction(const Reaction& shown, const Reaction& again) noexcept {
    Reaction r = again;
    r.gain = shown.gain + again.gain;
    r.coins = shown.coins + again.coins;
    r.first_today = shown.first_today || again.first_today;
    r.too_full = shown.too_full || again.too_full;
    r.welcome_back = shown.welcome_back;  // already greeted
    r.level_up = shown.level_up || again.level_up;
    r.new_gift = shown.new_gift || again.new_gift;
    return r;
}
}  // namespace screen
