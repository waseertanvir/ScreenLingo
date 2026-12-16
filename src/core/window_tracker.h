#pragma once

#include <optional>
#include <string>

#include "core/geometry.h"

namespace screenlingo {

// Screen positions are in logical pixels: the desktop's coordinate system,
// which differs from device pixels when the display is scaled.
struct WindowInfo {
    std::string appId;
    Rect bounds{};
};

class WindowTracker {
public:
    WindowTracker() = default;
    WindowTracker(const WindowTracker&) = delete;
    WindowTracker& operator=(const WindowTracker&) = delete;
    WindowTracker(WindowTracker&&) = delete;
    WindowTracker& operator=(WindowTracker&&) = delete;
    virtual ~WindowTracker() = default;

    // Returns nothing when no window has focus or it cannot be determined.
    virtual std::optional<WindowInfo> activeWindow() = 0;
};

}  // namespace screenlingo
