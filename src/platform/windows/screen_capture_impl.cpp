#include "platform/windows/screen_capture_impl.h"

#include <windows.h>

#include <memory>
#include <span>
#include <type_traits>

#include "core/raw_frame.h"

namespace screenlingo::win32 {

namespace {

struct ScreenDcReleaser {
    void operator()(HDC dc) const { ReleaseDC(nullptr, dc); }
};
struct DcDeleter {
    void operator()(HDC dc) const { DeleteDC(dc); }
};
struct ObjectDeleter {
    void operator()(HGDIOBJ object) const { DeleteObject(object); }
};
using ScreenDc = std::unique_ptr<std::remove_pointer_t<HDC>, ScreenDcReleaser>;
using MemoryDc = std::unique_ptr<std::remove_pointer_t<HDC>, DcDeleter>;
using Bitmap = std::unique_ptr<std::remove_pointer_t<HBITMAP>, ObjectDeleter>;

// A 32-bit top-down bitmap whose pixels the process can read directly.
struct PixelBuffer {
    Bitmap bitmap;
    const std::uint8_t* pixels = nullptr;
};

PixelBuffer createPixelBuffer(HDC compatibleWith, int width, int height) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;  // negative: the first row is the top one
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    Bitmap bitmap{CreateDIBSection(compatibleWith, &info, DIB_RGB_COLORS, &bits, nullptr, 0)};
    return PixelBuffer{.bitmap = std::move(bitmap),
                       .pixels = static_cast<const std::uint8_t*>(bits)};
}

BOOL CALLBACK collectMonitor(HMONITOR /*monitor*/, HDC /*dc*/, LPRECT bounds, LPARAM context) {
    auto* monitors = reinterpret_cast<std::vector<Rect>*>(context);  // NOLINT: Win32 callback
    monitors->push_back(Rect{.x = bounds->left,
                             .y = bounds->top,
                             .width = bounds->right - bounds->left,
                             .height = bounds->bottom - bounds->top});
    return TRUE;
}

std::optional<Image> copyFromScreen(const Rect& area) {
    const ScreenDc screen{GetDC(nullptr)};
    const MemoryDc memory{CreateCompatibleDC(screen.get())};
    if (!screen || !memory) {
        return std::nullopt;
    }
    const auto buffer = createPixelBuffer(screen.get(), area.width, area.height);
    if (!buffer.bitmap || buffer.pixels == nullptr) {
        return std::nullopt;
    }
    HGDIOBJ previous = SelectObject(memory.get(), buffer.bitmap.get());
    const BOOL copied =
        BitBlt(memory.get(), 0, 0, area.width, area.height, screen.get(), area.x, area.y, SRCCOPY);
    SelectObject(memory.get(), previous);
    if (copied == FALSE) {
        return std::nullopt;
    }
    const int bytesPerLine = area.width * BYTES_PER_PIXEL;
    const RawFrame frame{
        .pixels = std::span{buffer.pixels, static_cast<std::size_t>(bytesPerLine) *
                                               static_cast<std::size_t>(area.height)},
        .width = area.width,
        .height = area.height,
        .bytesPerLine = bytesPerLine,
        .order = ChannelOrder::Bgrx};
    return cropToRgba(frame, Rect{.x = 0, .y = 0, .width = area.width, .height = area.height});
}

}  // namespace

std::vector<Rect> ScreenCaptureImpl::monitors() const {
    std::vector<Rect> monitors;
    EnumDisplayMonitors(nullptr, nullptr, collectMonitor,
                        reinterpret_cast<LPARAM>(&monitors));  // NOLINT: Win32 callback context
    return monitors;
}

std::optional<CapturedImage> ScreenCaptureImpl::capture(const Rect& area, std::stop_token stop) {
    const auto monitor = monitorShowingMostOf(area);
    if (!monitor || stop.stop_requested()) {
        return std::nullopt;
    }
    const auto visible = intersection(area, *monitor);
    if (!visible) {
        return std::nullopt;
    }
    auto image = copyFromScreen(*visible);
    if (!image) {
        return std::nullopt;
    }
    return CapturedImage{.image = std::move(*image), .area = *visible};
}

std::optional<Rect> ScreenCaptureImpl::monitorShowingMostOf(const Rect& area) const {
    std::optional<Rect> best;
    std::int64_t bestOverlap = 0;
    for (const auto& monitor : monitors()) {
        const auto overlap = intersection(area, monitor);
        if (overlap && overlap->area() > bestOverlap) {
            best = monitor;
            bestOverlap = overlap->area();
        }
    }
    return best;
}

}  // namespace screenlingo::win32
