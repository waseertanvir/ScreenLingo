#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "core/pointer_tracker.h"
#include "core/screen_capture.h"
#include "core/window_tracker.h"

namespace screenlingo::platform {

struct DesktopSession {
    std::unique_ptr<WindowTracker> windows{};
    std::unique_ptr<PointerTracker> pointer{};
    std::unique_ptr<ScreenCapture> capture{};
    // Limitations the user should know about, e.g. a missing helper.
    std::vector<std::string> warnings{};
};

// Adjusts how Qt draws windows so the overlay can place chips at exact screen
// positions. Call before the QApplication is created.
void prepareOverlayPlatform();

// Connects to the running desktop. On Wayland this may ask the user, once,
// which screens to share; it needs a running Qt application object.
DesktopSession openDesktopSession(const std::filesystem::path& stateDirectory);

}  // namespace screenlingo::platform
