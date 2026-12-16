#pragma once

#include <optional>
#include <span>
#include <vector>

#include "core/block_translator.h"
#include "core/geometry.h"

namespace screenlingo {

struct Point {
    int x = 0;
    int y = 0;
};

struct Size {
    int width = 0;
    int height = 0;
};

// Gap between a text block and its chip, in logical pixels.
inline constexpr int kChipGap = 4;

// Places a chip of the given size directly below its text block, or above it
// when below would leave the screen, and keeps it horizontally on screen.
[[nodiscard]] Rect placeChip(const Rect& textBlock, Size chipSize, const Rect& screen);

// The index of the block whose rectangle is closest to the pointer, or nothing
// when the pointer position is unknown or there are no blocks.
[[nodiscard]] std::optional<std::size_t> nearestBlock(std::span<const TranslatedBlock> blocks,
                                                      std::optional<Point> pointer);

// The blocks a chip is shown for: those that were actually translated.
[[nodiscard]] std::vector<TranslatedBlock> blocksWithChips(std::span<const TranslatedBlock> blocks);

}  // namespace screenlingo
