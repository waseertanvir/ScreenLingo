#include "core/overlay.h"

#include <algorithm>

namespace screenlingo {

namespace {

bool isMostlyInside(const Rect& block, const Rect& area) {
    const auto overlap = intersection(block, area);
    return overlap && 2 * overlap->area() >= block.area();
}

}  // namespace

std::vector<TextBlock> withoutBlocksInside(std::vector<TextBlock> blocks,
                                           std::span<const Rect> areas) {
    std::erase_if(blocks, [areas](const TextBlock& block) {
        return std::ranges::any_of(
            areas, [&block](const Rect& area) { return isMostlyInside(block.bounds, area); });
    });
    return blocks;
}

}  // namespace screenlingo
