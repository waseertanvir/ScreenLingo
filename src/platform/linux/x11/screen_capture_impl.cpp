#include "platform/linux/x11/screen_capture_impl.h"

#include <xcb/randr.h>

#include <span>

#include "core/raw_frame.h"

namespace screenlingo::x11 {

namespace {

constexpr std::uint32_t ALL_PLANES = ~0U;

std::vector<Rect> activeMonitors(const Connection& connection) {
    std::vector<Rect> monitors;
    const auto cookie = xcb_randr_get_monitors(connection.get(), connection.root(), 1);
    const ReplyHandle<xcb_randr_get_monitors_reply_t> reply{
        xcb_randr_get_monitors_reply(connection.get(), cookie, nullptr)};
    if (!reply) {
        return monitors;
    }
    for (auto it = xcb_randr_get_monitors_monitors_iterator(reply.get()); it.rem > 0;
         xcb_randr_monitor_info_next(&it)) {
        monitors.push_back(Rect{
            .x = it.data->x, .y = it.data->y, .width = it.data->width, .height = it.data->height});
    }
    return monitors;
}

}  // namespace

std::vector<Rect> ScreenCaptureImpl::monitors() const {
    auto monitors = activeMonitors(connection_);
    if (monitors.empty()) {
        monitors.push_back(screenArea());
    }
    return monitors;
}

std::optional<CapturedImage> ScreenCaptureImpl::capture(const Rect& area, std::stop_token stop) {
    const auto visible = intersection(area, screenArea());
    if (!visible || stop.stop_requested()) {
        return std::nullopt;
    }
    const auto cookie =
        xcb_get_image(connection_.get(), XCB_IMAGE_FORMAT_Z_PIXMAP, connection_.root(),
                      static_cast<std::int16_t>(visible->x), static_cast<std::int16_t>(visible->y),
                      static_cast<std::uint16_t>(visible->width),
                      static_cast<std::uint16_t>(visible->height), ALL_PLANES);
    const ReplyHandle<xcb_get_image_reply_t> reply{
        xcb_get_image_reply(connection_.get(), cookie, nullptr)};
    if (!reply) {
        return std::nullopt;
    }
    const std::span<const std::uint8_t> pixels{
        xcb_get_image_data(reply.get()),
        static_cast<std::size_t>(xcb_get_image_data_length(reply.get()))};
    // 24- and 32-bit visuals both store pixels as BGRx words on little-endian machines.
    const RawFrame frame{.pixels = pixels,
                         .width = visible->width,
                         .height = visible->height,
                         .bytesPerLine = static_cast<int>(pixels.size()) / visible->height,
                         .order = ChannelOrder::Bgrx};
    auto image =
        cropToRgba(frame, Rect{.x = 0, .y = 0, .width = visible->width, .height = visible->height});
    if (!image) {
        return std::nullopt;
    }
    return CapturedImage{.image = std::move(*image), .area = *visible};
}

Rect ScreenCaptureImpl::screenArea() const {
    const auto& screen = connection_.screen();
    return Rect{.x = 0, .y = 0, .width = screen.width_in_pixels, .height = screen.height_in_pixels};
}

}  // namespace screenlingo::x11
