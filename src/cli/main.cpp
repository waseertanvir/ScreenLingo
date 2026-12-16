#include <exception>
#include <iostream>
#include <span>
#include <string_view>
#include <vector>

#include "cli/block_format.h"
#include "cli/command_line.h"
#include "core/block_translator.h"
#include "engines/bergamot/translator_factory.h"
#include "engines/cld3/language_detector_impl.h"
#include "engines/leptonica/image_file.h"
#include "engines/tesseract/ocr_engine_impl.h"
#include "platform/data_directory.h"
#include "platform/process_hardening.h"
#include "platform/system_language.h"

namespace screenlingo {
namespace {

constexpr int kSuccess = 0;
constexpr int kFailure = 1;
constexpr int kUsageFailure = 2;

cli::Options defaultOptions() {
    cli::Options defaults;
    defaults.modelDirectory = platform::defaultModelDirectory();
    defaults.targetLanguage = platform::systemLanguage();
    return defaults;
}

std::vector<TextBlock> recognizeText(const cli::Options& options) {
    const auto image = leptonica::loadImageFile(options.image);
    tesseract::OcrEngineImpl ocr{
        {.directory = options.modelDirectory / "tesseract", .name = options.ocrModel}};
    return ocr.recognize(image.view(), std::stop_token{});
}

std::vector<TranslatedBlock> translateBlocks(const cli::Options& options,
                                             std::span<const TextBlock> blocks) {
    cld3::LanguageDetectorImpl detector;
    const auto translator = bergamot::makeTranslator(options.modelDirectory);
    BlockTranslator blockTranslator{detector, *translator,
                                    TranslationSettings{.targetLanguage = options.targetLanguage}};
    return blockTranslator.translate(blocks, std::stop_token{});
}

int run(std::span<const std::string_view> arguments) {
    if (cli::wantsHelp(arguments)) {
        std::cout << cli::usage();
        return kSuccess;
    }
    const auto options = cli::parseCommandLine(arguments, defaultOptions());
    const auto blocks = recognizeText(options);
    std::cout << cli::formatBlocks(translateBlocks(options, blocks));
    return kSuccess;
}

}  // namespace
}  // namespace screenlingo

int main(int argc, char* argv[]) {
    using namespace screenlingo;
    platform::disableCoreDumps();
    const auto rawArguments = std::span{argv, static_cast<std::size_t>(argc)}.subspan(1);
    const std::vector<std::string_view> arguments{rawArguments.begin(), rawArguments.end()};
    try {
        return run(arguments);
    } catch (const cli::UsageError& error) {
        std::cerr << "error: " << error.what() << "\n\n" << cli::usage();
        return kUsageFailure;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return kFailure;
    }
}
