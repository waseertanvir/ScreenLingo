#include "platform/desktop_session.h"

#include <QByteArray>
#include <QtGlobal>

#include <cstdlib>
#include <string_view>

#include "platform/linux/gnome/pointer_tracker_impl.h"
#include "platform/linux/gnome/window_tracker_impl.h"
#include "platform/linux/wayland/screen_capture_impl.h"
#include "platform/linux/x11/pointer_tracker_impl.h"
#include "platform/linux/x11/screen_capture_impl.h"
#include "platform/linux/x11/window_tracker_impl.h"

namespace screenlingo::platform {

namespace {

class UnknownWindowTracker final : public WindowTracker {
public:
    std::optional<WindowInfo> activeWindow() override { return std::nullopt; }
};

class UnknownPointerTracker final : public PointerTracker {
public:
    std::optional<Point> pointer() override { return std::nullopt; }
};

DesktopSession openWaylandSession(const std::filesystem::path& stateDirectory) {
    DesktopSession session{.capture = std::make_unique<wayland::ScreenCaptureImpl>(
                               stateDirectory / "screencast-restore-token")};
    if (gnome::WindowTrackerImpl::available()) {
        session.windows = std::make_unique<gnome::WindowTrackerImpl>();
        session.pointer = std::make_unique<gnome::PointerTrackerImpl>();
    } else {
        session.windows = std::make_unique<UnknownWindowTracker>();
        session.pointer = std::make_unique<UnknownPointerTracker>();
        session.warnings.emplace_back(
            "the ScreenLingo GNOME Shell extension is not running, so translations cannot follow "
            "the pointer and whole monitors are scanned instead of the focused window (see "
            "scripts/install_gnome_extension.sh)");
    }
    return session;
}

DesktopSession openX11Session() {
    return DesktopSession{.windows = std::make_unique<x11::WindowTrackerImpl>(),
                          .pointer = std::make_unique<x11::PointerTrackerImpl>(),
                          .capture = std::make_unique<x11::ScreenCaptureImpl>()};
}

bool isWaylandSession() {
    const char* type = std::getenv("XDG_SESSION_TYPE");  // NOLINT(concurrency-mt-unsafe)
    return type != nullptr && std::string_view{type} == "wayland";
}

}  // namespace

// Wayland does not let applications choose where their windows go; through
// XWayland they can.
void prepareOverlayPlatform() {
    if (isWaylandSession() && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "xcb");
    }
}

DesktopSession openDesktopSession(const std::filesystem::path& stateDirectory) {
    return isWaylandSession() ? openWaylandSession(stateDirectory) : openX11Session();
}

}  // namespace screenlingo::platform
