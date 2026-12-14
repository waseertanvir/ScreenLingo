#pragma once

#include <filesystem>

namespace screenlingo::platform {

// Where scripts/setup_models.cmake installs models by default.
[[nodiscard]] std::filesystem::path defaultModelDirectory();

}  // namespace screenlingo::platform
