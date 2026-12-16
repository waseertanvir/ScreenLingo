#include "cli/command_line.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

namespace screenlingo::cli {

namespace {

class ArgumentReader {
public:
    explicit ArgumentReader(std::span<const std::string_view> arguments) : remaining_(arguments) {}

    [[nodiscard]] bool hasMore() const { return !remaining_.empty(); }

    std::string_view next() {
        const auto argument = remaining_.front();
        remaining_ = remaining_.subspan(1);
        return argument;
    }

    std::string_view valueFor(std::string_view option) {
        if (!hasMore()) {
            throw UsageError("missing value for " + std::string{option});
        }
        return next();
    }

private:
    std::span<const std::string_view> remaining_;
};

std::chrono::seconds parseSeconds(std::string_view text) {
    int seconds = 0;
    const char* last = std::to_address(text.end());
    const auto [end, error] = std::from_chars(std::to_address(text.begin()), last, seconds);
    if (error != std::errc{} || end != last || seconds < 0) {
        throw UsageError("--delay needs a whole number of seconds, got " + std::string{text});
    }
    return std::chrono::seconds{seconds};
}

struct ValueOption {
    std::string_view name;
    void (*apply)(Options& options, std::string_view value);
};

constexpr std::array kValueOptions{
    ValueOption{
        .name = "--models",
        .apply = [](Options& options, std::string_view value) { options.modelDirectory = value; }},
    ValueOption{
        .name = "--state",
        .apply = [](Options& options, std::string_view value) { options.stateDirectory = value; }},
    ValueOption{
        .name = "--ocr-model",
        .apply = [](Options& options, std::string_view value) { options.ocrModel = value; }},
    ValueOption{
        .name = "--target",
        .apply = [](Options& options, std::string_view value) { options.targetLanguage = value; }},
    ValueOption{.name = "--delay",
                .apply = [](Options& options,
                            std::string_view value) { options.delay = parseSeconds(value); }},
};

bool isOption(std::string_view argument) {
    return argument.starts_with("--");
}

void setImage(Options& options, std::string_view argument) {
    if (!options.image.empty()) {
        throw UsageError("only one image can be given");
    }
    options.image = argument;
}

void applyOption(Options& options, std::string_view option, ArgumentReader& reader) {
    if (option == "--screen") {
        options.source = InputSource::Screen;
        return;
    }
    for (const auto& valueOption : kValueOptions) {
        if (valueOption.name == option) {
            valueOption.apply(options, reader.valueFor(option));
            return;
        }
    }
    throw UsageError("unknown option " + std::string{option});
}

void requireOneInput(const Options& options) {
    const bool hasImage = !options.image.empty();
    if (options.source == InputSource::Screen && hasImage) {
        throw UsageError("give either an image or --screen, not both");
    }
    if (options.source == InputSource::ImageFile && !hasImage) {
        throw UsageError("no image given");
    }
}

}  // namespace

bool wantsHelp(std::span<const std::string_view> arguments) {
    return std::ranges::any_of(arguments, [](std::string_view argument) {
        return argument == "--help" || argument == "-h";
    });
}

Options parseCommandLine(std::span<const std::string_view> arguments, Options defaults) {
    Options options = std::move(defaults);
    options.image.clear();
    ArgumentReader reader{arguments};
    while (reader.hasMore()) {
        const auto argument = reader.next();
        if (isOption(argument)) {
            applyOption(options, argument, reader);
        } else {
            setImage(options, argument);
        }
    }
    requireOneInput(options);
    return options;
}

std::string usage() {
    return "usage: screenlingo-cli [options] IMAGE\n"
           "       screenlingo-cli [options] --screen\n"
           "\n"
           "Recognizes the text in IMAGE, or in the active window with --screen, and prints\n"
           "each text block with its position, its language and, for foreign text, its\n"
           "translation.\n"
           "\n"
           "options:\n"
           "  --screen           scan the active window instead of an image file\n"
           "  --delay SECONDS    wait before scanning, to switch to another window\n"
           "  --models DIR       model directory (default: the per-user data directory)\n"
           "  --state DIR        where to keep the screen-sharing permission token\n"
           "  --ocr-model NAME   Tesseract model to use (default: script/Latin)\n"
           "  --target LANG      language to translate into (default: the system language)\n"
           "  -h, --help         show this help\n";
}

}  // namespace screenlingo::cli
