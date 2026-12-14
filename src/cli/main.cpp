#include <exception>
#include <iostream>
#include <span>
#include <string_view>
#include <vector>

#include "cli/block_format.h"
#include "cli/command_line.h"
#include "engines/leptonica/image_file.h"
#include "engines/tesseract/ocr_engine_impl.h"
#include "platform/data_directory.h"
#include "platform/process_hardening.h"

namespace screenlingo {
namespace {

constexpr int kSuccess = 0;
constexpr int kFailure = 1;
constexpr int kUsageFailure = 2;

int run(std::span<const std::string_view> arguments) {
    if (cli::wantsHelp(arguments)) {
        std::cout << cli::usage();
        return kSuccess;
    }
    const auto options = cli::parseCommandLine(arguments, platform::defaultModelDirectory());
    const auto image = leptonica::loadImageFile(options.image);
    tesseract::OcrEngineImpl ocr{
        {.directory = options.modelDirectory / "tesseract", .name = options.ocrModel}};
    const auto blocks = ocr.recognize(image.view(), std::stop_token{});
    std::cout << cli::formatBlocks(blocks);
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
