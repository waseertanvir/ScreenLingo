#pragma once

#include <span>
#include <string>

#include "core/block_translator.h"

namespace screenlingo::cli {

[[nodiscard]] std::string formatBlocks(std::span<const TranslatedBlock> blocks);

}  // namespace screenlingo::cli
