#pragma once

#include <span>
#include <vector>

#include "core/text_block.h"

namespace screenlingo {

// Turns the line fragments an OCR engine finds into the blocks a reader would
// see. Fragments may arrive in any order.
[[nodiscard]] std::vector<TextBlock> assembleBlocks(std::span<const TextLine> fragments);

// Joins fragments that sit on the same row with no more than a word gap between
// them. Returns lines ordered top to bottom.
[[nodiscard]] std::vector<TextLine> joinLineFragments(std::span<const TextLine> fragments);

// Groups lines stacked closely, overlapping horizontally and set in a similar
// font size. Lines are expected top to bottom.
[[nodiscard]] std::vector<TextBlock> groupLinesIntoBlocks(std::span<const TextLine> lines);

}  // namespace screenlingo
