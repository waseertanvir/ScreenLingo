#pragma once

#include <filesystem>

namespace screenlingo::platform {

// Where scripts/setup_models.cmake installs models by default.
[[nodiscard]] std::filesystem::path defaultModelDirectory();

// Where small pieces of state live, such as the screen-sharing permission
// token. Never used for captured pixels or recognized text.
[[nodiscard]] std::filesystem::path defaultStateDirectory();

}  // namespace screenlingo::platform
