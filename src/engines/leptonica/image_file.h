#pragma once

#include <filesystem>

#include "core/image.h"

namespace screenlingo::leptonica {

// Decodes PNG, JPEG, TIFF, WebP and the other formats Leptonica understands.
[[nodiscard]] Image loadImageFile(const std::filesystem::path& path);

}  // namespace screenlingo::leptonica
