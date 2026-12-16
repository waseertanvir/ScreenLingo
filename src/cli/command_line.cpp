#include "cli/command_line.h"

#include <algorithm>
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
    if (option == "--models") {
        options.modelDirectory = reader.valueFor(option);
    } else if (option == "--ocr-model") {
        options.ocrModel = reader.valueFor(option);
    } else if (option == "--target") {
        options.targetLanguage = reader.valueFor(option);
    } else {
        throw UsageError("unknown option " + std::string{option});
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
    if (options.image.empty()) {
        throw UsageError("no image given");
    }
    return options;
}

std::string usage() {
    return "usage: screenlingo-cli [options] IMAGE\n"
           "\n"
           "Recognizes the text in IMAGE and prints each text block with its bounding box,\n"
           "its language and, for foreign text, its translation.\n"
           "\n"
           "options:\n"
           "  --models DIR       model directory (default: the per-user data directory)\n"
           "  --ocr-model NAME   Tesseract model to use (default: script/Latin)\n"
           "  --target LANG      language to translate into (default: the system language)\n"
           "  -h, --help         show this help\n";
}

}  // namespace screenlingo::cli
