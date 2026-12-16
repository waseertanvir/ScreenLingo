#include "core/geometry.h"

#include <algorithm>

namespace screenlingo {

Rect boundingUnion(const Rect& first, const Rect& second) {
    const int left = std::min(first.x, second.x);
    const int top = std::min(first.y, second.y);
    const int right = std::max(first.right(), second.right());
    const int bottom = std::max(first.bottom(), second.bottom());
    return Rect{.x = left, .y = top, .width = right - left, .height = bottom - top};
}

std::optional<Rect> intersection(const Rect& first, const Rect& second) {
    const int left = std::max(first.x, second.x);
    const int top = std::max(first.y, second.y);
    const int right = std::min(first.right(), second.right());
    const int bottom = std::min(first.bottom(), second.bottom());
    if (right <= left || bottom <= top) {
        return std::nullopt;
    }
    return Rect{.x = left, .y = top, .width = right - left, .height = bottom - top};
}

}  // namespace screenlingo
