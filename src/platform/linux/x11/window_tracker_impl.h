#pragma once

#include "core/window_tracker.h"
#include "platform/linux/x11/connection.h"

namespace screenlingo::x11 {

// Follows the window manager's _NET_ACTIVE_WINDOW hint.
class WindowTrackerImpl final : public WindowTracker {
public:
    WindowTrackerImpl();

    std::optional<WindowInfo> activeWindow() override;

private:
    [[nodiscard]] xcb_window_t activeWindowId() const;
    [[nodiscard]] std::optional<Rect> clientArea(xcb_window_t window) const;
    [[nodiscard]] std::string applicationClass(xcb_window_t window) const;

    Connection connection_;
    xcb_atom_t activeWindowAtom_;
};

}  // namespace screenlingo::x11
