#include "core/raw_frame.h"

namespace screenlingo {

namespace {

constexpr std::uint8_t OPAQUE_ALPHA = 255;

void convertRow(std::span<const std::uint8_t> source, std::span<std::uint8_t> target,
                ChannelOrder order) {
    const bool swapRedAndBlue = order == ChannelOrder::Bgrx;
    for (std::size_t offset = 0; offset < target.size(); offset += BYTES_PER_PIXEL) {
        target[offset] = source[offset + (swapRedAndBlue ? 2 : 0)];
        target[offset + 1] = source[offset + 1];
        target[offset + 2] = source[offset + (swapRedAndBlue ? 0 : 2)];
        target[offset + 3] = OPAQUE_ALPHA;
    }
}

}  // namespace

std::optional<Image> cropToRgba(const RawFrame& frame, const Rect& area) {
    const auto clipped =
        intersection(area, Rect{.x = 0, .y = 0, .width = frame.width, .height = frame.height});
    if (!clipped) {
        return std::nullopt;
    }
    Image image{clipped->width, clipped->height};
    const auto rowBytes = static_cast<std::size_t>(clipped->width) * BYTES_PER_PIXEL;
    const auto firstColumn = static_cast<std::size_t>(clipped->x) * BYTES_PER_PIXEL;
    for (int y = 0; y < clipped->height; ++y) {
        const auto rowStart =
            static_cast<std::size_t>(clipped->y + y) * static_cast<std::size_t>(frame.bytesPerLine);
        convertRow(frame.pixels.subspan(rowStart + firstColumn, rowBytes), image.row(y),
                   frame.order);
    }
    return image;
}

}  // namespace screenlingo
