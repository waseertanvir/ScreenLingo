#pragma once

#include <windows.h>

#include "core/window_tracker.h"

namespace screenlingo::win32 {

// Follows the foreground window, the one receiving keyboard input.
class WindowTrackerImpl final : public WindowTracker {
public:
    std::optional<WindowInfo> activeWindow() override;

private:
    [[nodiscard]] static std::optional<Rect> clientArea(HWND window);
    [[nodiscard]] static std::string applicationName(HWND window);
};

}  // namespace screenlingo::win32
