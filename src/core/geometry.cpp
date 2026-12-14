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

}  // namespace screenlingo
