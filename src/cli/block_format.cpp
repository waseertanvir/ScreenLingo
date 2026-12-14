#include "cli/block_format.h"

#include <cmath>
#include <format>
#include <sstream>
#include <string_view>

namespace screenlingo::cli {

namespace {

std::string formatHeader(std::size_t number, const TextBlock& block) {
    const auto& box = block.bounds;
    return std::format("block {}  x={} y={} w={} h={}  confidence={}\n", number, box.x, box.y,
                       box.width, box.height, std::lround(block.confidence));
}

std::string indentLines(std::string_view text) {
    std::string indented;
    std::istringstream lines{std::string{text}};
    for (std::string line; std::getline(lines, line);) {
        indented += "  " + line + "\n";
    }
    return indented;
}

}  // namespace

std::string formatBlocks(std::span<const TextBlock> blocks) {
    if (blocks.empty()) {
        return "no text found\n";
    }
    std::string output;
    for (std::size_t index = 0; index < blocks.size(); ++index) {
        if (index > 0) {
            output += "\n";
        }
        output += formatHeader(index + 1, blocks[index]);
        output += indentLines(blocks[index].text);
    }
    return output;
}

}  // namespace screenlingo::cli
