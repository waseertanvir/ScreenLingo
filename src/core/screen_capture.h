#pragma once

#include <optional>
#include <stop_token>
#include <vector>

#include "core/geometry.h"
#include "core/image.h"

namespace screenlingo {

// A captured part of the screen. The image may be larger than area when the
// display is scaled: it holds device pixels, area is in logical pixels.
struct CapturedImage {
    Image image;
    Rect area;
};

class ScreenCapture {
public:
    ScreenCapture() = default;
    ScreenCapture(const ScreenCapture&) = delete;
    ScreenCapture& operator=(const ScreenCapture&) = delete;
    ScreenCapture(ScreenCapture&&) = delete;
    ScreenCapture& operator=(ScreenCapture&&) = delete;
    virtual ~ScreenCapture() = default;

    // The logical screen area of every monitor that can be captured.
    [[nodiscard]] virtual std::vector<Rect> monitors() const = 0;

    // Captures the part of area that lies on one monitor (the one holding
    // most of it). Returns nothing if no frame arrives or stop is requested.
    virtual std::optional<CapturedImage> capture(const Rect& area, std::stop_token stop) = 0;
};

// Converts a rectangle in captured-image pixels to logical screen coordinates.
[[nodiscard]] Rect toScreenCoordinates(const Rect& imageRect, const CapturedImage& captured);

}  // namespace screenlingo
