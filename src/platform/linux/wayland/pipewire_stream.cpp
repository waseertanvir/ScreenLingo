#include "platform/linux/wayland/pipewire_stream.h"

#include <pipewire/pipewire.h>
#include <spa/param/video/format-utils.h>
#include <spa/pod/builder.h>

#include <array>
#include <stdexcept>

namespace screenlingo::wayland {

namespace {

// Scans need at most a few frames a second; a cap keeps copying cheap while
// the screen is busy.
constexpr int MAX_FRAMES_PER_SECOND = 5;
constexpr int BYTES_PER_FRAME_PIXEL = 4;

struct ThreadLoopDeleter {
    void operator()(pw_thread_loop* loop) const { pw_thread_loop_destroy(loop); }
};
struct ContextDeleter {
    void operator()(pw_context* context) const { pw_context_destroy(context); }
};
struct CoreDeleter {
    void operator()(pw_core* core) const { pw_core_disconnect(core); }
};
struct StreamDeleter {
    void operator()(pw_stream* stream) const { pw_stream_destroy(stream); }
};

class LoopLock {
public:
    explicit LoopLock(pw_thread_loop* loop) : loop_(loop) { pw_thread_loop_lock(loop_); }
    ~LoopLock() { pw_thread_loop_unlock(loop_); }

    LoopLock(const LoopLock&) = delete;
    LoopLock& operator=(const LoopLock&) = delete;
    LoopLock(LoopLock&&) = delete;
    LoopLock& operator=(LoopLock&&) = delete;

private:
    pw_thread_loop* loop_;
};

void initializePipeWireOnce() {
    static std::once_flag once;
    std::call_once(once, [] { pw_init(nullptr, nullptr); });
}

std::optional<ChannelOrder> channelOrderOf(spa_video_format format) {
    switch (format) {
        case SPA_VIDEO_FORMAT_BGRx:
        case SPA_VIDEO_FORMAT_BGRA:
            return ChannelOrder::Bgrx;
        case SPA_VIDEO_FORMAT_RGBx:
        case SPA_VIDEO_FORMAT_RGBA:
            return ChannelOrder::Rgbx;
        default:
            return std::nullopt;
    }
}

// Offers only 32-bit formats the CPU can convert, and no DMA-BUF modifiers,
// so the compositor sends frames in shared memory.
const spa_pod* buildFormatOffer(spa_pod_builder& builder) {
    spa_rectangle defaultSize{.width = 1920, .height = 1080};
    spa_rectangle minimumSize{.width = 1, .height = 1};
    spa_rectangle maximumSize{.width = 16384, .height = 16384};
    spa_fraction variableRate{.num = 0, .denom = 1};
    spa_fraction maximumRate{.num = MAX_FRAMES_PER_SECOND, .denom = 1};
    return static_cast<const spa_pod*>(spa_pod_builder_add_object(
        &builder, SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat, SPA_FORMAT_mediaType,
        SPA_POD_Id(SPA_MEDIA_TYPE_video), SPA_FORMAT_mediaSubtype,
        SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw), SPA_FORMAT_VIDEO_format,
        SPA_POD_CHOICE_ENUM_Id(5, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx,
                               SPA_VIDEO_FORMAT_BGRA, SPA_VIDEO_FORMAT_RGBx, SPA_VIDEO_FORMAT_RGBA),
        SPA_FORMAT_VIDEO_size,
        SPA_POD_CHOICE_RANGE_Rectangle(&defaultSize, &minimumSize, &maximumSize),
        SPA_FORMAT_VIDEO_framerate,
        SPA_POD_CHOICE_RANGE_Fraction(&variableRate, &variableRate, &maximumRate),
        SPA_FORMAT_VIDEO_maxFramerate,
        SPA_POD_CHOICE_RANGE_Fraction(&maximumRate, &variableRate, &maximumRate)));
}

// Connect to the given node and map buffers into memory for reading. The enum
// holds bit flags, so their combination is not one of its enumerators.
pw_stream_flags streamFlags() {
    constexpr auto STREAM_FLAGS = PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS;
    return static_cast<pw_stream_flags>(
        STREAM_FLAGS);  // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
}

}  // namespace

struct PipeWireStream::Handles {
    std::unique_ptr<pw_thread_loop, ThreadLoopDeleter> loop;
    std::unique_ptr<pw_context, ContextDeleter> context;
    std::unique_ptr<pw_core, CoreDeleter> core;
    std::unique_ptr<pw_stream, StreamDeleter> stream;
    spa_hook listener{};
    pw_stream_events events{};
};

PipeWireStream::PipeWireStream(platform::UniqueFd remote, std::uint32_t nodeId)
    : handles_(std::make_unique<Handles>()) {
    connect(std::move(remote), nodeId);
}

PipeWireStream::~PipeWireStream() {
    // Stop the thread before its objects go away; members are destroyed after.
    if (handles_->loop) {
        pw_thread_loop_stop(handles_->loop.get());
    }
}

std::optional<OwnedFrame> PipeWireStream::latestFrame(std::chrono::milliseconds timeout) {
    std::unique_lock lock{mutex_};
    frameArrived_.wait_for(lock, timeout, [this] { return latest_.has_value(); });
    return latest_;
}

void PipeWireStream::handleParamChanged(void* self, std::uint32_t id, const spa_pod* param) {
    if (param != nullptr && id == SPA_PARAM_Format) {
        static_cast<PipeWireStream*>(self)->onFormatChanged(param);
    }
}

void PipeWireStream::handleProcess(void* self) {
    static_cast<PipeWireStream*>(self)->onFrameReady();
}

void PipeWireStream::connect(platform::UniqueFd remote, std::uint32_t nodeId) {
    startThread();
    const LoopLock lock{handles_->loop.get()};
    createStream(std::move(remote));
    listenForFrames();
    connectStream(nodeId);
}

void PipeWireStream::startThread() {
    initializePipeWireOnce();
    handles_->loop.reset(pw_thread_loop_new("screenlingo-capture", nullptr));
    handles_->context.reset(
        pw_context_new(pw_thread_loop_get_loop(handles_->loop.get()), nullptr, 0));
    if (!handles_->context || pw_thread_loop_start(handles_->loop.get()) < 0) {
        throw std::runtime_error("cannot start the PipeWire thread");
    }
}

void PipeWireStream::createStream(platform::UniqueFd remote) {
    handles_->core.reset(
        pw_context_connect_fd(handles_->context.get(), remote.release(), nullptr, 0));
    if (!handles_->core) {
        throw std::runtime_error("cannot connect to the screen-cast PipeWire remote");
    }
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): PipeWire's property list API
    auto* properties = pw_properties_new(PW_KEY_MEDIA_TYPE, "Video", PW_KEY_MEDIA_CATEGORY,
                                         "Capture", PW_KEY_MEDIA_ROLE, "Screen", nullptr);
    handles_->stream.reset(pw_stream_new(handles_->core.get(), "ScreenLingo", properties));
}

void PipeWireStream::connectStream(std::uint32_t nodeId) {
    std::array<std::uint8_t, 1024> buffer{};
    spa_pod_builder builder{};
    spa_pod_builder_init(&builder, buffer.data(), buffer.size());
    std::array<const spa_pod*, 1> params{buildFormatOffer(builder)};
    if (pw_stream_connect(handles_->stream.get(), PW_DIRECTION_INPUT, nodeId, streamFlags(),
                          params.data(), params.size()) < 0) {
        throw std::runtime_error("cannot connect to the screen-cast stream");
    }
}

void PipeWireStream::listenForFrames() {
    handles_->events.version = PW_VERSION_STREAM_EVENTS;
    handles_->events.param_changed = &handleParamChanged;
    handles_->events.process = &handleProcess;
    pw_stream_add_listener(handles_->stream.get(), &handles_->listener, &handles_->events, this);
}

void PipeWireStream::onFormatChanged(const spa_pod* format) {
    spa_video_info_raw info{};
    if (spa_format_video_raw_parse(format, &info) < 0) {
        return;
    }
    const auto order = channelOrderOf(info.format);
    if (!order) {
        return;
    }
    width_ = static_cast<int>(info.size.width);
    height_ = static_cast<int>(info.size.height);
    order_ = *order;
    requestCpuReadableBuffers();
}

void PipeWireStream::requestCpuReadableBuffers() {
    std::array<std::uint8_t, 256> buffer{};
    spa_pod_builder builder{};
    spa_pod_builder_init(&builder, buffer.data(), buffer.size());
    std::array<const spa_pod*, 1> params{static_cast<const spa_pod*>(spa_pod_builder_add_object(
        &builder, SPA_TYPE_OBJECT_ParamBuffers, SPA_PARAM_Buffers, SPA_PARAM_BUFFERS_dataType,
        SPA_POD_CHOICE_FLAGS_Int((1 << SPA_DATA_MemPtr) | (1 << SPA_DATA_MemFd))))};
    pw_stream_update_params(handles_->stream.get(), params.data(), params.size());
}

void PipeWireStream::onFrameReady() {
    pw_stream* stream = handles_->stream.get();
    pw_buffer* buffer = pw_stream_dequeue_buffer(stream);
    if (buffer == nullptr) {
        return;
    }
    // Only the newest frame matters; hand older ones straight back.
    while (pw_buffer* newer = pw_stream_dequeue_buffer(stream)) {
        pw_stream_queue_buffer(stream, buffer);
        buffer = newer;
    }
    const spa_data& data = *buffer->buffer->datas;
    if (data.data != nullptr && data.chunk != nullptr && data.chunk->size > 0) {
        const std::span<const std::uint8_t> mapped{static_cast<const std::uint8_t*>(data.data),
                                                   data.maxsize};
        const int bytesPerLine =
            data.chunk->stride > 0 ? data.chunk->stride : width_ * BYTES_PER_FRAME_PIXEL;
        storeFrame(mapped.subspan(data.chunk->offset, data.chunk->size), bytesPerLine);
    }
    pw_stream_queue_buffer(stream, buffer);
}

void PipeWireStream::storeFrame(std::span<const std::uint8_t> bytes, int bytesPerLine) {
    if (width_ <= 0 ||
        bytes.size() < static_cast<std::size_t>(bytesPerLine) * static_cast<std::size_t>(height_)) {
        return;
    }
    {
        const std::scoped_lock lock{mutex_};
        if (!latest_) {
            latest_.emplace();
        }
        latest_->pixels.assign(bytes.begin(), bytes.end());
        latest_->width = width_;
        latest_->height = height_;
        latest_->bytesPerLine = bytesPerLine;
        latest_->order = order_;
    }
    frameArrived_.notify_all();
}

}  // namespace screenlingo::wayland
