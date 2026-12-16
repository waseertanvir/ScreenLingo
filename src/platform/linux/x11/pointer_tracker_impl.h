#pragma once

#include "core/pointer_tracker.h"
#include "platform/linux/x11/connection.h"

namespace screenlingo::x11 {

class PointerTrackerImpl final : public PointerTracker {
public:
    std::optional<Point> pointer() override;

private:
    Connection connection_;
};

}  // namespace screenlingo::x11
