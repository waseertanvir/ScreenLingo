#pragma once

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <vector>

#include "core/raw_frame.h"
#include "platform/linux/unique_fd.h"

struct spa_pod;  // NOLINT(readability-identifier-naming): PipeWire's C type

namespace screenlingo::wayland {

// A frame copied out of PipeWire, owning its pixels.
struct OwnedFrame {
    std::vector<std::uint8_t> pixels;
    int width = 0;
    int height = 0;
    int bytesPerLine = 0;
    ChannelOrder order = ChannelOrder::Bgrx;

    [[nodiscard]] RawFrame view() const {
        return RawFrame{.pixels = pixels,
                        .width = width,
                        .height = height,
                        .bytesPerLine = bytesPerLine,
                        .order = order};
    }
};

// Receives one screen-cast stream on PipeWire's own thread and keeps the most
// recent frame. Compositors send frames only when the screen changes, so an
// idle screen costs nothing.
class PipeWireStream {
public:
    PipeWireStream(platform::UniqueFd remote, std::uint32_t nodeId);
    ~PipeWireStream();

    PipeWireStream(const PipeWireStream&) = delete;
    PipeWireStream& operator=(const PipeWireStream&) = delete;
    PipeWireStream(PipeWireStream&&) = delete;
    PipeWireStream& operator=(PipeWireStream&&) = delete;

    // Copies out the latest frame, waiting up to timeout for the first one.
    std::optional<OwnedFrame> latestFrame(std::chrono::milliseconds timeout);

private:
    struct Handles;

    // PipeWire calls these on its own thread.
    static void handleParamChanged(void* self, std::uint32_t id, const spa_pod* param);
    static void handleProcess(void* self);

    void connect(platform::UniqueFd remote, std::uint32_t nodeId);
    void startThread();
    void createStream(platform::UniqueFd remote);
    void listenForFrames();
    void connectStream(std::uint32_t nodeId);
    void onFormatChanged(const spa_pod* format);
    void requestCpuReadableBuffers();
    void onFrameReady();
    void storeFrame(std::span<const std::uint8_t> bytes, int bytesPerLine);

    std::unique_ptr<Handles> handles_;

    std::mutex mutex_;
    std::condition_variable frameArrived_;
    std::optional<OwnedFrame> latest_;
    int width_ = 0;
    int height_ = 0;
    ChannelOrder order_ = ChannelOrder::Bgrx;
};

}  // namespace screenlingo::wayland
