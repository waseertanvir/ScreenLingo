#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace screenlingo {

inline constexpr int BYTES_PER_PIXEL = 4;

struct Rgba {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
    std::uint8_t alpha = 0;

    friend bool operator==(const Rgba&, const Rgba&) = default;
};

// Non-owning view of tightly or loosely packed RGBA pixels. Captures hand these
// to the pipeline so frames never have to be copied between stages.
struct ImageView {
    std::span<const std::uint8_t> pixels;
    int width = 0;
    int height = 0;
    int bytesPerLine = 0;
};

class Image {
public:
    Image(int width, int height);

    [[nodiscard]] int width() const { return width_; }
    [[nodiscard]] int height() const { return height_; }
    [[nodiscard]] ImageView view() const;

    [[nodiscard]] Rgba pixel(int x, int y) const;
    void setPixel(int x, int y, Rgba color);

    // The bytes of one row, for converting whole frames quickly.
    [[nodiscard]] std::span<std::uint8_t> row(int y);

private:
    [[nodiscard]] std::size_t offsetOf(int x, int y) const;

    int width_;
    int height_;
    std::vector<std::uint8_t> pixels_;
};

}  // namespace screenlingo
