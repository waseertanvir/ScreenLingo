#pragma once

#include <filesystem>
#include <string_view>

namespace screenlingo::test {

[[nodiscard]] std::filesystem::path fixture(std::string_view name);

// SCREENLINGO_MODELS_DIR overrides the directory configured at build time.
[[nodiscard]] std::filesystem::path modelDirectory();

}  // namespace screenlingo::test
