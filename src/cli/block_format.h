#pragma once

#include <span>
#include <string>

#include "core/text_block.h"

namespace screenlingo::cli {

[[nodiscard]] std::string formatBlocks(std::span<const TextBlock> blocks);

}  // namespace screenlingo::cli
