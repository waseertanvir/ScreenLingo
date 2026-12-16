#include "core/screen_capture.h"

#include <cmath>

namespace screenlingo {

namespace {

int scaled(int value, double factor) {
    return static_cast<int>(std::lround(value * factor));
}

}  // namespace

Rect toScreenCoordinates(const Rect& imageRect, const CapturedImage& captured) {
    const double xFactor =
        static_cast<double>(captured.area.width) / static_cast<double>(captured.image.width());
    const double yFactor =
        static_cast<double>(captured.area.height) / static_cast<double>(captured.image.height());
    return Rect{.x = captured.area.x + scaled(imageRect.x, xFactor),
                .y = captured.area.y + scaled(imageRect.y, yFactor),
                .width = scaled(imageRect.width, xFactor),
                .height = scaled(imageRect.height, yFactor)};
}

}  // namespace screenlingo
