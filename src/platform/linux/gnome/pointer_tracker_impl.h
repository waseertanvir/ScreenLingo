#pragma once

#include "core/pointer_tracker.h"

namespace screenlingo::gnome {

// Asks the ScreenLingo GNOME Shell extension where the pointer is; GNOME on
// Wayland tells applications only while the pointer is over their own windows.
class PointerTrackerImpl final : public PointerTracker {
public:
    std::optional<Point> pointer() override;
};

}  // namespace screenlingo::gnome
