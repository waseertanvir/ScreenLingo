#pragma once

#include "core/screen_capture.h"

namespace screenlingo::win32 {

// Copies pixels from the composed desktop with GDI. Coordinates are physical
// pixels: the process is per-monitor DPI aware, so nothing is scaled.
class ScreenCaptureImpl final : public ScreenCapture {
public:
    [[nodiscard]] std::vector<Rect> monitors() const override;
    std::optional<CapturedImage> capture(const Rect& area, std::stop_token stop) override;

private:
    [[nodiscard]] std::optional<Rect> monitorShowingMostOf(const Rect& area) const;
};

}  // namespace screenlingo::win32
