#include "platform/desktop_session.h"

#include <windows.h>

#include <QByteArray>
#include <QtGlobal>

#include "platform/windows/pointer_tracker_impl.h"
#include "platform/windows/screen_capture_impl.h"
#include "platform/windows/window_tracker_impl.h"

namespace screenlingo::platform {

// Window bounds, the pointer and captured pixels all come in physical pixels
// once the process is per-monitor DPI aware. Turning off Qt's own scaling
// makes the chips use the same coordinates, even across monitors with
// different scale factors.
void prepareOverlayPlatform() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (qEnvironmentVariableIsEmpty("QT_ENABLE_HIGHDPI_SCALING")) {
        qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    }
}

DesktopSession openDesktopSession(const std::filesystem::path& /*stateDirectory*/) {
    // The command-line tool never calls prepareOverlayPlatform(); without DPI
    // awareness Windows would report scaled, virtualized coordinates. It fails
    // harmlessly when Qt has already set it.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    return DesktopSession{.windows = std::make_unique<win32::WindowTrackerImpl>(),
                          .pointer = std::make_unique<win32::PointerTrackerImpl>(),
                          .capture = std::make_unique<win32::ScreenCaptureImpl>()};
}

}  // namespace screenlingo::platform
