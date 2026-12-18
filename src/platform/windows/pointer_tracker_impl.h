#pragma once

#include "core/pointer_tracker.h"

namespace screenlingo::win32 {

class PointerTrackerImpl final : public PointerTracker {
public:
    std::optional<Point> pointer() override;
};

}  // namespace screenlingo::win32
