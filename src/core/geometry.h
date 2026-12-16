#pragma once

#include <cstdint>
#include <optional>

namespace screenlingo {

struct Rect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    [[nodiscard]] int right() const { return x + width; }
    [[nodiscard]] int bottom() const { return y + height; }
    [[nodiscard]] std::int64_t area() const {
        return static_cast<std::int64_t>(width) * static_cast<std::int64_t>(height);
    }

    friend bool operator==(const Rect&, const Rect&) = default;
};

[[nodiscard]] Rect boundingUnion(const Rect& first, const Rect& second);

// Returns nothing when the rectangles do not overlap.
[[nodiscard]] std::optional<Rect> intersection(const Rect& first, const Rect& second);

}  // namespace screenlingo
