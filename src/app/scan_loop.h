#pragma once

#include <chrono>
#include <thread>

#include "core/overlay.h"
#include "engines/engine_set.h"
#include "platform/desktop_session.h"

namespace screenlingo {

// Scans the screen on a worker thread and shows each result in the overlay.
// Stops and joins when destroyed.
class ScanLoop {
public:
    ScanLoop(EngineSettings settings, platform::DesktopSession& session, Overlay& overlay,
             std::chrono::milliseconds interval);

private:
    void run(const std::stop_token& stop);
    void scanRepeatedly(EngineSet& engines, const std::stop_token& stop);

    EngineSettings settings_;
    platform::DesktopSession& session_;
    Overlay& overlay_;
    std::chrono::milliseconds interval_;
    std::jthread thread_;  // last, so it starts after everything it uses exists
};

}  // namespace screenlingo
