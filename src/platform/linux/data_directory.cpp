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

std::filesystem::path userDataDirectory() {
    auto xdgDataHome = environmentPath("XDG_DATA_HOME");
    if (!xdgDataHome.empty()) {
        return xdgDataHome;
    }
    return environmentPath("HOME") / ".local" / "share";
}

}  // namespace

std::filesystem::path defaultModelDirectory() {
    return userDataDirectory() / "screenlingo" / "models";
}

}  // namespace screenlingo::platform
