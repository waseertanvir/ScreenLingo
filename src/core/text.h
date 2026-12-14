#pragma once

#include <string_view>

namespace screenlingo {

[[nodiscard]] std::string_view trimWhitespace(std::string_view text);

}  // namespace screenlingo
