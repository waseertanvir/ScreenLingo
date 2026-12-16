#include "platform/data_directory.h"

#include <cstdlib>
#include <string_view>

namespace screenlingo::platform {

namespace {

std::filesystem::path environmentPath(const char* name) {
    const char* value =
        std::getenv(name);  // NOLINT(concurrency-mt-unsafe): read before threads start
    return value == nullptr ? std::filesystem::path{} : std::filesystem::path{value};
}

// The XDG base directory in variable, or its default below the home directory.
std::filesystem::path xdgDirectory(const char* variable, const std::filesystem::path& fallback) {
    auto configured = environmentPath(variable);
    if (!configured.empty()) {
        return configured;
    }
    return environmentPath("HOME") / fallback;
}

}  // namespace

std::filesystem::path defaultModelDirectory() {
    return xdgDirectory("XDG_DATA_HOME", ".local/share") / "screenlingo" / "models";
}

std::filesystem::path defaultStateDirectory() {
    return xdgDirectory("XDG_STATE_HOME", ".local/state") / "screenlingo";
}

}  // namespace screenlingo::platform
