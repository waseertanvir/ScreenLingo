#pragma once

#include <string>

#include "core/geometry.h"

namespace screenlingo {

struct TextLine {
    std::string text;
    Rect bounds;
    float confidence = 0.0F;
};

struct TextBlock {
    std::string text;  // lines joined with '\n'
    Rect bounds;
    float confidence = 0.0F;
};

}  // namespace screenlingo
