#pragma once

#include <optional>
#include <span>
#include <vector>

#include "core/block_translator.h"
#include "core/geometry.h"

namespace screenlingo {

struct Size {
    int width = 0;
    int height = 0;
};

// Gap between a text block and its chip, in logical pixels.
inline constexpr int CHIP_GAP = 4;

// Places a chip of the given size directly below its text block, or above it
// when below would leave the screen, and keeps it horizontally on screen.
[[nodiscard]] Rect placeChip(const Rect& textBlock, Size chipSize, const Rect& screen);

// The index of the block under the pointer, allowing a small margin so the
// gaps between lines of a paragraph do not count as leaving it.
[[nodiscard]] std::optional<std::size_t> blockUnder(std::span<const TranslatedBlock> blocks,
                                                    Point pointer);

// The blocks a chip can be shown for: those that were actually translated.
[[nodiscard]] std::vector<TranslatedBlock> blocksWithChips(std::span<const TranslatedBlock> blocks);

}  // namespace screenlingo
