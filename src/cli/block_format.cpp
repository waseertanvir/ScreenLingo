#include "cli/block_format.h"

#include <cmath>
#include <format>
#include <sstream>
#include <string_view>

namespace screenlingo::cli {

namespace {

std::string describeLanguage(const TranslatedBlock& block) {
    switch (block.outcome) {
        case Outcome::Translated:
            return "language=" + block.sourceLanguage;
        case Outcome::AlreadyInTarget:
            return "language=" + block.sourceLanguage + ", already in target language";
        case Outcome::NeverTranslate:
            return "language=" + block.sourceLanguage + ", never translated";
        case Outcome::NoModel:
            return "language=" + block.sourceLanguage + ", no model installed";
        case Outcome::UnknownLanguage:
            break;
    }
    return "language unknown";
}

std::string formatHeader(std::size_t number, const TranslatedBlock& translated) {
    const auto& box = translated.block.bounds;
    return std::format("block {}  x={} y={} w={} h={}  confidence={}  {}\n", number, box.x, box.y,
                       box.width, box.height, std::lround(translated.block.confidence),
                       describeLanguage(translated));
}

std::string indentLines(std::string_view text, std::string_view prefix) {
    std::string indented;
    std::istringstream lines{std::string{text}};
    for (std::string line; std::getline(lines, line);) {
        indented += std::string{prefix} + line + "\n";
    }
    return indented;
}

std::string formatBlock(std::size_t number, const TranslatedBlock& translated) {
    auto output = formatHeader(number, translated);
    output += indentLines(translated.block.text, "  ");
    if (translated.outcome == Outcome::Translated) {
        output += indentLines(translated.translation, "  => ");
    }
    return output;
}

}  // namespace

std::string formatBlocks(std::span<const TranslatedBlock> blocks) {
    if (blocks.empty()) {
        return "no text found\n";
    }
    std::string output;
    for (std::size_t index = 0; index < blocks.size(); ++index) {
        if (index > 0) {
            output += "\n";
        }
        output += formatBlock(index + 1, blocks[index]);
    }
    return output;
}

}  // namespace screenlingo::cli
