#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include "core/screen_capture.h"
#include "platform/linux/wayland/pipewire_stream.h"
#include "platform/linux/wayland/portal_screen_cast.h"

namespace screenlingo::wayland {

// Captures through the screen-cast portal, one PipeWire stream per monitor.
class ScreenCaptureImpl final : public ScreenCapture {
public:
    explicit ScreenCaptureImpl(const std::filesystem::path& restoreTokenFile);
    ~ScreenCaptureImpl() override;

    ScreenCaptureImpl(const ScreenCaptureImpl&) = delete;
    ScreenCaptureImpl& operator=(const ScreenCaptureImpl&) = delete;
    ScreenCaptureImpl(ScreenCaptureImpl&&) = delete;
    ScreenCaptureImpl& operator=(ScreenCaptureImpl&&) = delete;

    [[nodiscard]] std::vector<Rect> monitors() const override;
    std::optional<CapturedImage> capture(const Rect& area, std::stop_token stop) override;

private:
    struct Monitor {
        Rect area;
        std::unique_ptr<PipeWireStream> stream;
    };

    [[nodiscard]] const Monitor* monitorShowingMostOf(const Rect& area) const;

    PortalScreenCast portal_;
    std::vector<Monitor> monitors_;
};

}  // namespace screenlingo::wayland
