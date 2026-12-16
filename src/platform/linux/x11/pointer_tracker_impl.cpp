#include "platform/linux/x11/pointer_tracker_impl.h"

namespace screenlingo::x11 {

std::optional<Point> PointerTrackerImpl::pointer() {
    const auto cookie = xcb_query_pointer(connection_.get(), connection_.root());
    const ReplyHandle<xcb_query_pointer_reply_t> reply{
        xcb_query_pointer_reply(connection_.get(), cookie, nullptr)};
    if (!reply || reply->same_screen == 0) {
        return std::nullopt;
    }
    return Point{.x = reply->root_x, .y = reply->root_y};
}

}  // namespace screenlingo::x11
