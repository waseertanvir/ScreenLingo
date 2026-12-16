#pragma once

#include "core/window_tracker.h"

namespace screenlingo::gnome {

// GNOME on Wayland does not tell applications which window is focused or
// where it is. The bundled ScreenLingo GNOME Shell extension does, over D-Bus.
// Safe to use from any thread.
class WindowTrackerImpl final : public WindowTracker {
public:
    // False when the extension is not installed or not enabled.
    [[nodiscard]] static bool available();

    std::optional<WindowInfo> activeWindow() override;
};

}  // namespace screenlingo::gnome
