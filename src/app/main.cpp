#include <QApplication>
#include <QCommandLineParser>

#include <exception>
#include <iostream>

#include "app/scan_loop.h"
#include "platform/data_directory.h"
#include "platform/desktop_session.h"
#include "platform/process_hardening.h"
#include "platform/system_language.h"
#include "ui/overlay_impl.h"

namespace screenlingo {
namespace {

constexpr int FAILURE = 1;
constexpr int DEFAULT_INTERVAL_MILLISECONDS = 2000;

// Through UTF-16, which every platform's paths convert to without loss.
QString pathToQString(const std::filesystem::path& path) {
    return QString::fromStdU16String(path.u16string());
}

std::filesystem::path qStringToPath(const QString& text) {
    return std::filesystem::path{text.toStdU16String()};
}

struct AppOptions {
    EngineSettings engines;
    std::filesystem::path stateDirectory;
    std::chrono::milliseconds interval{DEFAULT_INTERVAL_MILLISECONDS};
};

AppOptions parseOptions(const QApplication& application) {
    const QCommandLineOption models{"models", "Model directory.", "dir",
                                    pathToQString(platform::defaultModelDirectory())};
    const QCommandLineOption state{"state", "Where to keep the screen-sharing permission token.",
                                   "dir", pathToQString(platform::defaultStateDirectory())};
    const QCommandLineOption target{"target", "Language to translate into.", "lang",
                                    QString::fromStdString(platform::systemLanguage())};
    const QCommandLineOption interval{"interval", "Milliseconds between scans.", "ms",
                                      QString::number(DEFAULT_INTERVAL_MILLISECONDS)};
    QCommandLineParser parser;
    parser.setApplicationDescription("Live offline on-screen translator.");
    parser.addHelpOption();
    parser.addOptions({models, state, target, interval});
    parser.process(application);
    return AppOptions{
        .engines = {.modelDirectory = qStringToPath(parser.value(models)),
                    .translation = {.targetLanguage = parser.value(target).toStdString()}},
        .stateDirectory = qStringToPath(parser.value(state)),
        .interval = std::chrono::milliseconds{parser.value(interval).toInt()}};
}

int run(const QApplication& application) {
    const auto options = parseOptions(application);
    auto session = platform::openDesktopSession(options.stateDirectory);
    platform::protectProcessMemory();
    for (const auto& warning : session.warnings) {
        std::cerr << "warning: " << warning << '\n';
    }
    ui::OverlayImpl overlay{*session.pointer};
    const ScanLoop scanLoop{options.engines, session, overlay, options.interval};
    return QApplication::exec();
}

}  // namespace
}  // namespace screenlingo

int main(int argc, char* argv[]) {
    using namespace screenlingo;
    platform::disableCoreDumps();
    platform::prepareOverlayPlatform();
    const QApplication application{argc, argv};
    QApplication::setApplicationName(QStringLiteral("ScreenLingo"));
    QApplication::setQuitOnLastWindowClosed(false);
    try {
        return run(application);
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return FAILURE;
    }
}
