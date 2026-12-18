#include "platform/data_directory.h"

#include <windows.h>

#include <knownfolders.h>
#include <shlobj.h>

#include <stdexcept>
#include <string>
#include <system_error>

namespace screenlingo::platform {

namespace {

constexpr DWORD MAX_EXECUTABLE_PATH = 32768;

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

std::filesystem::path executableDirectory() {
    std::wstring path(MAX_EXECUTABLE_PATH, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), MAX_EXECUTABLE_PATH);
    path.resize(length);
    return std::filesystem::path{path}.parent_path();
}

}  // namespace

// A "models" folder next to the executable wins, so an unzipped copy of
// ScreenLingo runs without installing anything.
std::filesystem::path defaultModelDirectory() {
    auto portable = executableDirectory() / "models";
    std::error_code error;
    if (std::filesystem::is_directory(portable, error)) {
        return portable;
    }
    return localAppData() / "ScreenLingo" / "models";
}

std::filesystem::path defaultStateDirectory() {
    return localAppData() / "ScreenLingo" / "state";
}

}  // namespace screenlingo::platform
