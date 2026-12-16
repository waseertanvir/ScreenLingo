#include "app/scan_loop.h"

#include <condition_variable>
#include <exception>
#include <iostream>
#include <mutex>

#include "core/scan_pipeline.h"

namespace screenlingo {

namespace {

// Sleeps for the interval, waking early when stop is requested.
void waitFor(std::chrono::milliseconds interval, const std::stop_token& stop) {
    std::mutex mutex;
    std::condition_variable_any wakeUp;
    std::unique_lock lock{mutex};
    wakeUp.wait_for(lock, stop, interval, [] { return false; });
}

}  // namespace

ScanLoop::ScanLoop(EngineSettings settings, platform::DesktopSession& session, Overlay& overlay,
                   std::chrono::milliseconds interval)
    : settings_(std::move(settings)),
      session_(session),
      overlay_(overlay),
      interval_(interval),
      thread_([this](const std::stop_token& stop) { run(stop); }) {}

void ScanLoop::run(const std::stop_token& stop) {
    try {
        // Engines live on this thread: loading models must not block the GUI.
        EngineSet engines{settings_};
        scanRepeatedly(engines, stop);
    } catch (const std::exception& error) {
        std::cerr << "error: scanning stopped: " << error.what() << '\n';
    }
}

void ScanLoop::scanRepeatedly(EngineSet& engines, const std::stop_token& stop) {
    ScanPipeline pipeline{*session_.windows, *session_.capture, engines.ocr(),
                          engines.blockTranslator()};
    while (!stop.stop_requested()) {
        const auto ownChips = overlay_.occupiedAreas();
        if (const auto result = pipeline.scan(stop, ownChips)) {
            overlay_.show(result->blocks);
        }
        waitFor(interval_, stop);
    }
}

}  // namespace screenlingo
