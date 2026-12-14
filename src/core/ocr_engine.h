#pragma once

#include <stop_token>
#include <vector>

#include "core/image.h"
#include "core/text_block.h"

namespace screenlingo {

class OcrEngine {
public:
    OcrEngine() = default;
    OcrEngine(const OcrEngine&) = delete;
    OcrEngine& operator=(const OcrEngine&) = delete;
    OcrEngine(OcrEngine&&) = delete;
    OcrEngine& operator=(OcrEngine&&) = delete;
    virtual ~OcrEngine() = default;

    // Returns no blocks when stop is requested before recognition finishes.
    virtual std::vector<TextBlock> recognize(const ImageView& image, std::stop_token stop) = 0;
};

}  // namespace screenlingo
