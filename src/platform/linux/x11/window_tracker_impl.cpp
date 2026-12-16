#include "platform/linux/x11/window_tracker_impl.h"

#include <span>
#include <string_view>

namespace screenlingo::x11 {

namespace {

constexpr std::uint32_t MAX_CLASS_LENGTH = 256;

// WM_CLASS holds "instance\0class\0"; the class names the application.
std::string classFromWmClass(std::string_view value) {
    const auto separator = value.find('\0');
    if (separator == std::string_view::npos) {
        return std::string{value};
    }
    auto applicationClass = value.substr(separator + 1);
    return std::string{applicationClass.substr(0, applicationClass.find('\0'))};
}

}  // namespace

WindowTrackerImpl::WindowTrackerImpl()
    : activeWindowAtom_(connection_.atom("_NET_ACTIVE_WINDOW")) {}

std::optional<WindowInfo> WindowTrackerImpl::activeWindow() {
    const auto window = activeWindowId();
    if (window == XCB_WINDOW_NONE) {
        return std::nullopt;
    }
    const auto area = clientArea(window);
    if (!area) {
        return std::nullopt;
    }
    return WindowInfo{.appId = applicationClass(window), .bounds = *area};
}

xcb_window_t WindowTrackerImpl::activeWindowId() const {
    const auto cookie = xcb_get_property(connection_.get(), 0, connection_.root(),
                                         activeWindowAtom_, XCB_ATOM_WINDOW, 0, 1);
    const ReplyHandle<xcb_get_property_reply_t> reply{
        xcb_get_property_reply(connection_.get(), cookie, nullptr)};
    if (!reply ||
        xcb_get_property_value_length(reply.get()) < static_cast<int>(sizeof(xcb_window_t))) {
        return XCB_WINDOW_NONE;
    }
    return *static_cast<const xcb_window_t*>(xcb_get_property_value(reply.get()));
}

std::optional<Rect> WindowTrackerImpl::clientArea(xcb_window_t window) const {
    auto* connection = connection_.get();
    const ReplyHandle<xcb_get_geometry_reply_t> geometry{
        xcb_get_geometry_reply(connection, xcb_get_geometry(connection, window), nullptr)};
    const ReplyHandle<xcb_translate_coordinates_reply_t> origin{xcb_translate_coordinates_reply(
        connection, xcb_translate_coordinates(connection, window, connection_.root(), 0, 0),
        nullptr)};
    if (!geometry || !origin) {
        return std::nullopt;
    }
    return Rect{.x = origin->dst_x,
                .y = origin->dst_y,
                .width = geometry->width,
                .height = geometry->height};
}

std::string WindowTrackerImpl::applicationClass(xcb_window_t window) const {
    const auto cookie = xcb_get_property(connection_.get(), 0, window, XCB_ATOM_WM_CLASS,
                                         XCB_ATOM_STRING, 0, MAX_CLASS_LENGTH);
    const ReplyHandle<xcb_get_property_reply_t> reply{
        xcb_get_property_reply(connection_.get(), cookie, nullptr)};
    if (!reply) {
        return {};
    }
    const auto length = static_cast<std::size_t>(xcb_get_property_value_length(reply.get()));
    const std::string_view value{static_cast<const char*>(xcb_get_property_value(reply.get())),
                                 length};
    return classFromWmClass(value);
}

}  // namespace screenlingo::x11
