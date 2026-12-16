#include "core/text.h"

#include <algorithm>
#include <array>
#include <cctype>

namespace screenlingo {

namespace {

struct CodePointRange {
    char32_t first;
    char32_t last;
};

// Non-ASCII blocks that hold punctuation, symbols, icons and emoji rather
// than letters. Private-use code points are mostly icon fonts in UIs.
constexpr std::array<CodePointRange, 8> kNonLetterRanges{{
    {.first = 0x0080, .last = 0x00BF},     // Latin-1 punctuation and symbols
    {.first = 0x00D7, .last = 0x00D7},     // multiplication sign
    {.first = 0x00F7, .last = 0x00F7},     // division sign
    {.first = 0x2000, .last = 0x2BFF},     // punctuation, arrows, maths, shapes, dingbats
    {.first = 0x3000, .last = 0x303F},     // CJK symbols and punctuation
    {.first = 0xE000, .last = 0xF8FF},     // private use
    {.first = 0xFF00, .last = 0xFF20},     // fullwidth punctuation
    {.first = 0x1F000, .last = 0x10FFFF},  // emoji and beyond
}};

// Length of a UTF-8 sequence from its first byte; 1 for invalid bytes so
// decoding always moves on.
std::size_t sequenceLength(unsigned char lead) {
    if (lead >= 0xF0) {
        return 4;
    }
    if (lead >= 0xE0) {
        return 3;
    }
    return lead >= 0xC0 ? 2 : 1;
}

char32_t decode(std::string_view sequence) {
    constexpr std::array<unsigned char, 5> kLeadMasks{0x00, 0x7F, 0x1F, 0x0F, 0x07};
    auto codePoint = static_cast<char32_t>(static_cast<unsigned char>(sequence.front()) &
                                           kLeadMasks.at(sequence.size()));
    for (const char continuation : sequence.substr(1)) {
        codePoint = (codePoint << 6U) | (static_cast<unsigned char>(continuation) & 0x3FU);
    }
    return codePoint;
}

bool isLetter(char32_t codePoint) {
    if (codePoint < 0x80) {
        return std::isalpha(static_cast<int>(codePoint)) != 0;
    }
    return std::ranges::none_of(kNonLetterRanges, [codePoint](const CodePointRange& range) {
        return codePoint >= range.first && codePoint <= range.last;
    });
}

// Letters and digits only, ASCII lowercased; everything else is dropped.
std::string wordingOf(std::string_view text) {
    std::string wording;
    for (const char character : text) {
        const auto byte = static_cast<unsigned char>(character);
        if (byte >= 0x80 || std::isalnum(byte) != 0) {
            wording += static_cast<char>(std::tolower(byte));
        }
    }
    return wording;
}

}  // namespace

std::string_view trimWhitespace(std::string_view text) {
    constexpr std::string_view kWhitespace = " \t\n\r\f\v";
    const auto first = text.find_first_not_of(kWhitespace);
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(kWhitespace);
    return text.substr(first, last - first + 1);
}

std::size_t countLetters(std::string_view utf8) {
    std::size_t letters = 0;
    while (!utf8.empty()) {
        const auto length =
            std::min(sequenceLength(static_cast<unsigned char>(utf8.front())), utf8.size());
        if (isLetter(decode(utf8.substr(0, length)))) {
            ++letters;
        }
        utf8.remove_prefix(length);
    }
    return letters;
}

bool sameWording(std::string_view first, std::string_view second) {
    return wordingOf(first) == wordingOf(second);
}

}  // namespace screenlingo
