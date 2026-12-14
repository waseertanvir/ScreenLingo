#pragma once

namespace screenlingo {

struct Rect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    [[nodiscard]] int right() const { return x + width; }
    [[nodiscard]] int bottom() const { return y + height; }

    friend bool operator==(const Rect&, const Rect&) = default;
};

[[nodiscard]] Rect boundingUnion(const Rect& first, const Rect& second);

}  // namespace screenlingo
