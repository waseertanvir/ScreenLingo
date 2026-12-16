#pragma once

#include <optional>
#include <span>
#include <stop_token>
#include <vector>

#include "core/block_translator.h"
#include "core/ocr_engine.h"
#include "core/screen_capture.h"
#include "core/window_tracker.h"

namespace screenlingo {

struct ScanResult {
    // The scanned screen area: the active window, or a whole monitor when the
    // active window is unknown.
    Rect area{};
    std::optional<WindowInfo> window{};
    // Block bounds are in logical screen coordinates.
    std::vector<TranslatedBlock> blocks{};
};

// One pass over the screen: find the active window, capture it, recognize its
// text and translate what is foreign.
class ScanPipeline {
public:
    ScanPipeline(WindowTracker& windows, ScreenCapture& capture, OcrEngine& ocr,
                 BlockTranslator& translator);

    // Text inside ignoredAreas (such as the overlay's own chips) is skipped.
    // Returns nothing when nothing could be captured or stop was requested.
    std::optional<ScanResult> scan(const std::stop_token& stop,
                                   std::span<const Rect> ignoredAreas = {});

private:
    [[nodiscard]] std::optional<Rect> fallbackArea() const;
    std::vector<TextBlock> recognize(const CapturedImage& captured, const std::stop_token& stop);

    WindowTracker& windows_;
    ScreenCapture& capture_;
    OcrEngine& ocr_;
    BlockTranslator& translator_;
};

}  // namespace screenlingo
