// screen: the bunny's visit, see visit_view.hpp. Pure C++.
#include "screen/core/visit_view.hpp"

namespace screen {

void visit_bunny(const VisitCtx& ctx, MascotLook& look, bool front) noexcept {
    // minimal version: the animal alone, no props (to be replaced by the bunny's own visit)
    (void)ctx;
    (void)look;
    (void)front;
}

}  // namespace screen
