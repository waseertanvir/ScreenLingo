#pragma once

#include <string>

namespace screenlingo::platform {

// The user's interface language as a translation model code ("en", "de"),
// or "en" when it cannot be determined.
[[nodiscard]] std::string systemLanguage();

}  // namespace screenlingo::platform
