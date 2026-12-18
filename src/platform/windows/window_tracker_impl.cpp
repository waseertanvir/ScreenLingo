#include "platform/windows/window_tracker_impl.h"

#include <array>
#include <filesystem>
#include <memory>

namespace screenlingo::win32 {

namespace {

struct HandleCloser {
    void operator()(HANDLE handle) const { CloseHandle(handle); }
};
using ProcessHandle = std::unique_ptr<void, HandleCloser>;

constexpr DWORD MAX_IMAGE_PATH = 32768;

ProcessHandle openProcessOf(HWND window) {
    DWORD processId = 0;
    GetWindowThreadProcessId(window, &processId);
    return ProcessHandle{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId)};
}

}  // namespace

std::optional<WindowInfo> WindowTrackerImpl::activeWindow() {
    HWND window = GetForegroundWindow();
    if (window == nullptr || IsIconic(window) != FALSE) {
        return std::nullopt;
    }
    const auto area = clientArea(window);
    if (!area) {
        return std::nullopt;
    }
    return WindowInfo{.appId = applicationName(window), .bounds = *area};
}

std::optional<Rect> WindowTrackerImpl::clientArea(HWND window) {
    RECT client{};
    POINT origin{.x = 0, .y = 0};
    if (GetClientRect(window, &client) == FALSE || ClientToScreen(window, &origin) == FALSE) {
        return std::nullopt;
    }
    const Rect area{.x = origin.x,
                    .y = origin.y,
                    .width = client.right - client.left,
                    .height = client.bottom - client.top};
    if (area.width <= 0 || area.height <= 0) {
        return std::nullopt;
    }
    return area;
}

// The executable's name without ".exe", e.g. "firefox".
std::string WindowTrackerImpl::applicationName(HWND window) {
    const auto process = openProcessOf(window);
    if (!process) {
        return {};
    }
    std::wstring path(MAX_IMAGE_PATH, L'\0');
    auto length = static_cast<DWORD>(path.size());
    if (QueryFullProcessImageNameW(process.get(), 0, path.data(), &length) == FALSE) {
        return {};
    }
    path.resize(length);
    // UTF-8 rather than the ANSI code page, which cannot hold every name.
    const auto name = std::filesystem::path{path}.stem().u8string();
    return std::string{name.begin(), name.end()};
}

}  // namespace screenlingo::win32
