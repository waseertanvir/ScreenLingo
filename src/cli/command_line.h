#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace screenlingo::cli {

enum class InputSource : std::uint8_t {
    ImageFile,
    Screen,  // the active window, or a whole monitor when it is unknown
};

struct Options {
    InputSource source = InputSource::ImageFile;
    std::filesystem::path image;
    std::chrono::seconds delay{0};
    std::filesystem::path modelDirectory;
    std::filesystem::path stateDirectory;
    std::string ocrModel = "script/Latin";
    std::string targetLanguage = "en";
};

class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

[[nodiscard]] bool wantsHelp(std::span<const std::string_view> arguments);

// Options not given on the command line keep their value from defaults.
[[nodiscard]] Options parseCommandLine(std::span<const std::string_view> arguments,
                                       Options defaults);

[[nodiscard]] std::string usage();

}  // namespace screenlingo::cli
