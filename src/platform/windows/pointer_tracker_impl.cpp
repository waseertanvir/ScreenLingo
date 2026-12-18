#include "platform/windows/pointer_tracker_impl.h"

#include <windows.h>

namespace screenlingo::win32 {

std::optional<Point> PointerTrackerImpl::pointer() {
    POINT position{};
    if (GetCursorPos(&position) == FALSE) {
        return std::nullopt;
    }
    return Point{.x = position.x, .y = position.y};
}

}  // namespace screenlingo::win32
