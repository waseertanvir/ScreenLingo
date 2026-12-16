#include "core/chip_layout.h"

#include <algorithm>
#include <iterator>

namespace screenlingo {

namespace {

// Line spacing inside a paragraph is a few pixels; this keeps the pointer
// "on" the block while it crosses those gaps or sits just at its edge.
constexpr int kHoverMargin = 6;

int clampedLeft(int preferredLeft, int width, const Rect& screen) {
    const int maximumLeft = std::max(screen.x, screen.right() - width);
    return std::clamp(preferredLeft, screen.x, maximumLeft);
}

Rect grown(const Rect& rect, int margin) {
    return Rect{.x = rect.x - margin,
                .y = rect.y - margin,
                .width = rect.width + (2 * margin),
                .height = rect.height + (2 * margin)};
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

std::optional<std::size_t> blockUnder(std::span<const TranslatedBlock> blocks, Point pointer) {
    const auto found = std::ranges::find_if(blocks, [pointer](const TranslatedBlock& block) {
        return grown(block.block.bounds, kHoverMargin).contains(pointer);
    });
    if (found == blocks.end()) {
        return std::nullopt;
    }
    return static_cast<std::size_t>(std::distance(blocks.begin(), found));
}

std::vector<TranslatedBlock> blocksWithChips(std::span<const TranslatedBlock> blocks) {
    std::vector<TranslatedBlock> translated;
    std::ranges::copy_if(blocks, std::back_inserter(translated), [](const TranslatedBlock& block) {
        return block.outcome == Outcome::Translated && !block.translation.empty();
    });
    return translated;
}

}  // namespace screenlingo
