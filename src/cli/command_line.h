#pragma once

#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace screenlingo::cli {

struct Options {
    std::filesystem::path image;
    std::filesystem::path modelDirectory;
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
