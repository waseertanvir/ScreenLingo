#include "platform/linux/wayland/screen_capture_impl.h"

#include <cmath>

#include "core/raw_frame.h"

namespace screenlingo::wayland {

namespace {

// The first frame can take a moment after connecting; later ones are instant.
constexpr std::chrono::milliseconds FRAME_TIMEOUT{2000};

int scaled(int value, double factor) {
    return static_cast<int>(std::lround(value * factor));
}

// Maps a logical area on a monitor to pixels of that monitor's frame.
Rect toFramePixels(const Rect& logical, const Rect& monitor, const OwnedFrame& frame) {
    const double xFactor = static_cast<double>(frame.width) / monitor.width;
    const double yFactor = static_cast<double>(frame.height) / monitor.height;
    return Rect{.x = scaled(logical.x - monitor.x, xFactor),
                .y = scaled(logical.y - monitor.y, yFactor),
                .width = scaled(logical.width, xFactor),
                .height = scaled(logical.height, yFactor)};
}

}  // namespace

ScreenCaptureImpl::ScreenCaptureImpl(const std::filesystem::path& restoreTokenFile)
    : portal_(restoreTokenFile) {
    for (const auto& stream : portal_.streams()) {
        monitors_.push_back(Monitor{.area = stream.area,
                                    .stream = std::make_unique<PipeWireStream>(
                                        portal_.openPipeWireRemote(), stream.nodeId)});
    }
}

ScreenCaptureImpl::~ScreenCaptureImpl() = default;

std::vector<Rect> ScreenCaptureImpl::monitors() const {
    std::vector<Rect> areas;
    areas.reserve(monitors_.size());
    for (const auto& monitor : monitors_) {
        areas.push_back(monitor.area);
    }
    return areas;
}

std::optional<CapturedImage> ScreenCaptureImpl::capture(const Rect& area, std::stop_token stop) {
    const auto* monitor = monitorShowingMostOf(area);
    if (monitor == nullptr || stop.stop_requested()) {
        return std::nullopt;
    }
    const auto visible = intersection(area, monitor->area);
    const auto frame = monitor->stream->latestFrame(FRAME_TIMEOUT);
    if (!visible || !frame) {
        return std::nullopt;
    }
    auto image = cropToRgba(frame->view(), toFramePixels(*visible, monitor->area, *frame));
    if (!image) {
        return std::nullopt;
    }
    return CapturedImage{.image = std::move(*image), .area = *visible};
}

const ScreenCaptureImpl::Monitor* ScreenCaptureImpl::monitorShowingMostOf(const Rect& area) const {
    const Monitor* best = nullptr;
    std::int64_t bestOverlap = 0;
    for (const auto& monitor : monitors_) {
        const auto overlap = intersection(area, monitor.area);
        if (overlap && overlap->area() > bestOverlap) {
            best = &monitor;
            bestOverlap = overlap->area();
        }
    }
    return best;
}

}  // namespace screenlingo::wayland
