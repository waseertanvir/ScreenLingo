#include "core/chip_layout.h"

#include <algorithm>
#include <iterator>
#include <limits>

namespace screenlingo {

namespace {

int clampedLeft(int preferredLeft, int width, const Rect& screen) {
    const int maximumLeft = std::max(screen.x, screen.right() - width);
    return std::clamp(preferredLeft, screen.x, maximumLeft);
}

// Squared distance from a point to the nearest point of a rectangle; zero inside.
std::int64_t distanceSquared(const Rect& rect, Point point) {
    const std::int64_t horizontal = std::max({rect.x - point.x, 0, point.x - rect.right()});
    const std::int64_t vertical = std::max({rect.y - point.y, 0, point.y - rect.bottom()});
    return (horizontal * horizontal) + (vertical * vertical);
}

}  // namespace

Rect placeChip(const Rect& textBlock, Size chipSize, const Rect& screen) {
    const int below = textBlock.bottom() + kChipGap;
    const int above = textBlock.y - kChipGap - chipSize.height;
    const bool fitsBelow = below + chipSize.height <= screen.bottom();
    const int top = fitsBelow || above < screen.y ? below : above;
    return Rect{.x = clampedLeft(textBlock.x, chipSize.width, screen),
                .y = top,
                .width = chipSize.width,
                .height = chipSize.height};
}

std::optional<std::size_t> nearestBlock(std::span<const TranslatedBlock> blocks,
                                        std::optional<Point> pointer) {
    if (!pointer || blocks.empty()) {
        return std::nullopt;
    }
    std::size_t nearest = 0;
    auto nearestDistance = std::numeric_limits<std::int64_t>::max();
    for (std::size_t index = 0; index < blocks.size(); ++index) {
        const auto distance = distanceSquared(blocks[index].block.bounds, *pointer);
        if (distance < nearestDistance) {
            nearest = index;
            nearestDistance = distance;
        }
    }
    return nearest;
}

std::vector<TranslatedBlock> blocksWithChips(std::span<const TranslatedBlock> blocks) {
    std::vector<TranslatedBlock> translated;
    std::ranges::copy_if(blocks, std::back_inserter(translated), [](const TranslatedBlock& block) {
        return block.outcome == Outcome::Translated && !block.translation.empty();
    });
    return translated;
}

}  // namespace screenlingo
