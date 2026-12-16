#include "core/scan_pipeline.h"

#include <algorithm>

#include "core/overlay.h"
#include "core/text.h"

namespace screenlingo {

namespace {

// Screens are full of icons, thumbnails and decorations that OCR turns into
// low-confidence fragments; those are not worth translating.
constexpr float MINIMUM_OCR_CONFIDENCE = 60.0F;
constexpr std::size_t MINIMUM_LETTERS = 3;

bool isReadableText(const TextBlock& block) {
    return block.confidence >= MINIMUM_OCR_CONFIDENCE &&
           countLetters(block.text) >= MINIMUM_LETTERS;
}

}  // namespace

ScanPipeline::ScanPipeline(WindowTracker& windows, ScreenCapture& capture, OcrEngine& ocr,
                           BlockTranslator& translator)
    : windows_(windows), capture_(capture), ocr_(ocr), translator_(translator) {}

std::optional<ScanResult> ScanPipeline::scan(const std::stop_token& stop,
                                             std::span<const Rect> ignoredAreas) {
    ScanResult result{.window = windows_.activeWindow()};
    const auto area = result.window ? std::optional{result.window->bounds} : fallbackArea();
    if (!area) {
        return std::nullopt;
    }
    const auto captured = capture_.capture(*area, stop);
    if (!captured || stop.stop_requested()) {
        return std::nullopt;
    }
    result.area = captured->area;
    const auto blocks = withoutBlocksInside(recognize(*captured, stop), ignoredAreas);
    result.blocks = translator_.translate(blocks, stop);
    if (stop.stop_requested()) {
        return std::nullopt;
    }
    return result;
}

// Without a known active window the first monitor is scanned whole, which is
// slower but still useful.
std::optional<Rect> ScanPipeline::fallbackArea() const {
    const auto monitors = capture_.monitors();
    if (monitors.empty()) {
        return std::nullopt;
    }
    return monitors.front();
}

std::vector<TextBlock> ScanPipeline::recognize(const CapturedImage& captured,
                                               const std::stop_token& stop) {
    auto blocks = ocr_.recognize(captured.image.view(), stop);
    std::erase_if(blocks, [](const TextBlock& block) { return !isReadableText(block); });
    for (auto& block : blocks) {
        block.bounds = toScreenCoordinates(block.bounds, captured);
    }
    return blocks;
}

}  // namespace screenlingo
