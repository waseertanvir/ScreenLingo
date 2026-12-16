#pragma once

#include "core/screen_capture.h"
#include "platform/linux/x11/connection.h"

namespace screenlingo::x11 {

// Reads pixels straight from the X server's root window.
class ScreenCaptureImpl final : public ScreenCapture {
public:
    ScreenCaptureImpl() = default;

    [[nodiscard]] std::vector<Rect> monitors() const override;
    std::optional<CapturedImage> capture(const Rect& area, std::stop_token stop) override;

private:
    [[nodiscard]] Rect screenArea() const;

    Connection connection_;
};

}  // namespace screenlingo::x11
