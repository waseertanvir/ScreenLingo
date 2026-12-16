#pragma once

#include <optional>

#include "core/geometry.h"

namespace screenlingo {

class PointerTracker {
public:
    PointerTracker() = default;
    PointerTracker(const PointerTracker&) = delete;
    PointerTracker& operator=(const PointerTracker&) = delete;
    PointerTracker(PointerTracker&&) = delete;
    PointerTracker& operator=(PointerTracker&&) = delete;
    virtual ~PointerTracker() = default;

    // The pointer in logical screen coordinates, or nothing when unknown.
    virtual std::optional<Point> pointer() = 0;
};

}  // namespace screenlingo
