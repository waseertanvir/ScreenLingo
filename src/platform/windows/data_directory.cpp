#include "platform/data_directory.h"

#include <knownfolders.h>
#include <shlobj.h>
#include <windows.h>

#include <stdexcept>

namespace screenlingo::platform {

namespace {

// %LOCALAPPDATA%: per user and per machine, never roamed to other computers,
// which suits 2 GB of models and a machine-specific state file.
std::filesystem::path localAppData() {
    PWSTR folder = nullptr;
    const HRESULT result = SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &folder);
    if (FAILED(result)) {
        CoTaskMemFree(folder);
        throw std::runtime_error("cannot find the local application data folder");
    }
    std::filesystem::path path{folder};
    CoTaskMemFree(folder);
    return path;
}

}  // namespace

std::filesystem::path defaultModelDirectory() {
    return localAppData() / "ScreenLingo" / "models";
}

std::filesystem::path defaultStateDirectory() {
    return localAppData() / "ScreenLingo" / "state";
}

}  // namespace screenlingo::platform
