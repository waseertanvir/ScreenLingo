#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "core/geometry.h"
#include "core/image.h"

namespace screenlingo {

// Byte order of 32-bit pixels as screen capture APIs deliver them.
enum class ChannelOrder : std::uint8_t {
    Bgrx,  // X11 and most compositors on little-endian machines
    Rgbx,
};

// A frame exactly as a capture API delivered it, before conversion.
struct RawFrame {
    std::span<const std::uint8_t> pixels;
    int width = 0;
    int height = 0;
    int bytesPerLine = 0;
    ChannelOrder order = ChannelOrder::Bgrx;
};

// Copies part of a frame (in frame pixels) into an opaque RGBA image. The
// area is clipped to the frame; returns nothing if nothing is left.
[[nodiscard]] std::optional<Image> cropToRgba(const RawFrame& frame, const Rect& area);

}  // namespace screenlingo
