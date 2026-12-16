#include "core/image.h"

#include <stdexcept>
#include <string>

namespace screenlingo {

namespace {

std::size_t byteCount(int width, int height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("image size must be positive, got " + std::to_string(width) +
                                    "x" + std::to_string(height));
    }
    return static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * BYTES_PER_PIXEL;
}

}  // namespace

Image::Image(int width, int height)
    : width_(width), height_(height), pixels_(byteCount(width, height)) {}

ImageView Image::view() const {
    return ImageView{.pixels = pixels_,
                     .width = width_,
                     .height = height_,
                     .bytesPerLine = width_ * BYTES_PER_PIXEL};
}

Rgba Image::pixel(int x, int y) const {
    const auto offset = offsetOf(x, y);
    return Rgba{.red = pixels_.at(offset),
                .green = pixels_.at(offset + 1),
                .blue = pixels_.at(offset + 2),
                .alpha = pixels_.at(offset + 3)};
}

void Image::setPixel(int x, int y, Rgba color) {
    const auto offset = offsetOf(x, y);
    pixels_.at(offset) = color.red;
    pixels_.at(offset + 1) = color.green;
    pixels_.at(offset + 2) = color.blue;
    pixels_.at(offset + 3) = color.alpha;
}

std::span<std::uint8_t> Image::row(int y) {
    const auto rowBytes = static_cast<std::size_t>(width_) * BYTES_PER_PIXEL;
    return std::span{pixels_}.subspan(offsetOf(0, y), rowBytes);
}

std::size_t Image::offsetOf(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        throw std::out_of_range("pixel (" + std::to_string(x) + ", " + std::to_string(y) +
                                ") is outside the image");
    }
    return (static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
            static_cast<std::size_t>(x)) *
           BYTES_PER_PIXEL;
}

}  // namespace screenlingo
