#include <QCoreApplication>

#include <exception>
#include <format>
#include <iostream>
#include <span>
#include <string_view>
#include <thread>
#include <vector>

#include "cli/block_format.h"
#include "cli/command_line.h"
#include "core/scan_pipeline.h"
#include "engines/engine_set.h"
#include "engines/leptonica/image_file.h"
#include "platform/data_directory.h"
#include "platform/desktop_session.h"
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
    defaults.stateDirectory = platform::defaultStateDirectory();
    defaults.targetLanguage = platform::systemLanguage();
    return defaults;
}

EngineSettings engineSettings(const cli::Options& options) {
    return EngineSettings{.modelDirectory = options.modelDirectory,
                          .ocrModel = options.ocrModel,
                          .translation = {.targetLanguage = options.targetLanguage}};
}

void printImageFile(const cli::Options& options) {
    platform::protectProcessMemory();
    EngineSet engines{engineSettings(options)};
    const auto image = leptonica::loadImageFile(options.image);
    const auto blocks = engines.ocr().recognize(image.view(), std::stop_token{});
    std::cout << cli::formatBlocks(engines.blockTranslator().translate(blocks, std::stop_token{}));
}

std::string describeScannedArea(const ScanResult& result) {
    const auto& area = result.area;
    const auto where = std::format("x={} y={} w={} h={}", area.x, area.y, area.width, area.height);
    if (result.window) {
        return std::format("window {}  {}\n\n", result.window->appId, where);
    }
    return std::format("monitor  {} (active window unknown)\n\n", where);
}

void printScreen(const cli::Options& options) {
    auto session = platform::openDesktopSession(options.stateDirectory);
    platform::protectProcessMemory();
    for (const auto& warning : session.warnings) {
        std::cerr << "warning: " << warning << '\n';
    }
    std::this_thread::sleep_for(options.delay);
    EngineSet engines{engineSettings(options)};
    ScanPipeline pipeline{*session.windows, *session.capture, engines.ocr(),
                          engines.blockTranslator()};
    const auto result = pipeline.scan(std::stop_token{});
    if (!result) {
        throw std::runtime_error("nothing could be captured");
    }
    std::cout << describeScannedArea(*result) << cli::formatBlocks(result->blocks);
}

int run(std::span<const std::string_view> arguments) {
    if (cli::wantsHelp(arguments)) {
        std::cout << cli::usage();
        return kSuccess;
    }
    const auto options = cli::parseCommandLine(arguments, defaultOptions());
    if (options.source == cli::InputSource::Screen) {
        printScreen(options);
    } else {
        printImageFile(options);
    }
    return kSuccess;
}

}  // namespace
}  // namespace screenlingo

int main(int argc, char* argv[]) {
    using namespace screenlingo;
    platform::disableCoreDumps();
    // The screen-cast portal answers through D-Bus signals, which need Qt's event loop.
    const QCoreApplication application{argc, argv};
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
