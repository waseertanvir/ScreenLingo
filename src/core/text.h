#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace screenlingo {

[[nodiscard]] std::string_view trimWhitespace(std::string_view text);

// Counts the letters in UTF-8 text, so digits, punctuation, symbols and
// dashes do not count. Non-ASCII characters count unless they are in a
// punctuation or symbol block; the exact script does not matter here.
[[nodiscard]] std::size_t countLetters(std::string_view utf8);

// Whether two texts say the same thing apart from case, spacing and
// surrounding punctuation, e.g. a "translation" that changed nothing.
[[nodiscard]] bool sameWording(std::string_view first, std::string_view second);

}  // namespace screenlingo
