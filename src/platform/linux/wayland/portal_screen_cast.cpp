#include "platform/linux/wayland/portal_screen_cast.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusUnixFileDescriptor>
#include <fcntl.h>

#include <fstream>
#include <stdexcept>

#include "platform/linux/wayland/portal_request.h"

namespace screenlingo::wayland {

namespace {

constexpr QLatin1StringView PORTAL_SERVICE{"org.freedesktop.portal.Desktop"};
constexpr QLatin1StringView PORTAL_PATH{"/org/freedesktop/portal/desktop"};

constexpr uint SOURCE_MONITOR = 1;
constexpr uint CURSOR_HIDDEN = 1;
// Keep the permission until the user revokes it, not just for this run.
constexpr uint PERSIST_UNTIL_REVOKED = 2;

// The portal returns position and size as (ii) structures.
std::pair<int, int> readIntPair(const QVariant& value) {
    const auto argument = value.value<QDBusArgument>();
    int first = 0;
    int second = 0;
    argument.beginStructure();
    argument >> first >> second;
    argument.endStructure();
    return {first, second};
}

PortalStream readStream(const QDBusArgument& argument) {
    uint nodeId = 0;
    QVariantMap properties;
    argument.beginStructure();
    argument >> nodeId >> properties;
    argument.endStructure();
    const auto [x, y] = readIntPair(properties.value(QStringLiteral("position")));
    const auto [width, height] = readIntPair(properties.value(QStringLiteral("size")));
    return PortalStream{.nodeId = nodeId,
                        .area = {.x = x, .y = y, .width = width, .height = height}};
}

std::vector<PortalStream> readStreams(const QVariant& value) {
    std::vector<PortalStream> streams;
    const auto argument = value.value<QDBusArgument>();
    argument.beginArray();
    while (!argument.atEnd()) {
        streams.push_back(readStream(argument));
    }
    argument.endArray();
    return streams;
}

constexpr uint RESPONSE_CANCELLED = 1;

QVariantMap requireResults(PortalRequest& request, const char* step) {
    auto results = request.waitForResults();
    if (!results) {
        const char* reason = request.response() == RESPONSE_CANCELLED
                                 ? "screen sharing was cancelled at "
                                 : "the screen-cast portal failed at ";
        throw std::runtime_error(std::string{reason} + step + " (response " +
                                 std::to_string(request.response()) + ")");
    }
    return *results;
}

void requireSuccess(const QDBusMessage& reply, const char* step) {
    if (reply.type() == QDBusMessage::ErrorMessage) {
        throw std::runtime_error(std::string{"screen-cast portal error at "} + step + ": " +
                                 reply.errorMessage().toStdString());
    }
}

}  // namespace

PortalScreenCast::PortalScreenCast(std::filesystem::path restoreTokenFile)
    : portal_(PORTAL_SERVICE, PORTAL_PATH, QStringLiteral("org.freedesktop.portal.ScreenCast"),
              QDBusConnection::sessionBus()),
      restoreTokenFile_(std::move(restoreTokenFile)) {
    if (!portal_.isValid()) {
        throw std::runtime_error("the xdg-desktop-portal screen-cast service is not available");
    }
    createSession();
    selectSources();
    start();
}

PortalScreenCast::~PortalScreenCast() {
    if (!sessionHandle_.isEmpty()) {
        QDBusInterface session(PORTAL_SERVICE, sessionHandle_,
                               QStringLiteral("org.freedesktop.portal.Session"),
                               QDBusConnection::sessionBus());
        session.call(QStringLiteral("Close"));
    }
}

platform::UniqueFd PortalScreenCast::openPipeWireRemote() {
    const QDBusReply<QDBusUnixFileDescriptor> reply = portal_.call(
        QStringLiteral("OpenPipeWireRemote"), QDBusObjectPath(sessionHandle_), QVariantMap{});
    if (!reply.isValid()) {
        throw std::runtime_error("cannot open the PipeWire remote: " +
                                 reply.error().message().toStdString());
    }
    // The descriptor object closes its copy, so keep a duplicate.
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): fcntl is variadic by definition
    return platform::UniqueFd{fcntl(reply.value().fileDescriptor(), F_DUPFD_CLOEXEC, 3)};
}

void PortalScreenCast::createSession() {
    PortalRequest request;
    const QVariantMap options{
        {QStringLiteral("handle_token"), request.token()},
        {QStringLiteral("session_handle_token"), request.token()},
    };
    requireSuccess(portal_.call(QStringLiteral("CreateSession"), options), "CreateSession");
    sessionHandle_ =
        requireResults(request, "CreateSession").value(QStringLiteral("session_handle")).toString();
}

void PortalScreenCast::selectSources() {
    PortalRequest request;
    QVariantMap options{
        {QStringLiteral("handle_token"), request.token()},
        {QStringLiteral("types"), SOURCE_MONITOR},
        {QStringLiteral("multiple"), true},
        {QStringLiteral("cursor_mode"), CURSOR_HIDDEN},
        {QStringLiteral("persist_mode"), PERSIST_UNTIL_REVOKED},
    };
    if (const auto token = readRestoreToken(); !token.isEmpty()) {
        options.insert(QStringLiteral("restore_token"), token);
    }
    requireSuccess(
        portal_.call(QStringLiteral("SelectSources"), QDBusObjectPath(sessionHandle_), options),
        "SelectSources");
    requireResults(request, "SelectSources");
}

void PortalScreenCast::start() {
    PortalRequest request;
    const QVariantMap options{{QStringLiteral("handle_token"), request.token()}};
    requireSuccess(
        portal_.call(QStringLiteral("Start"), QDBusObjectPath(sessionHandle_), QString{}, options),
        "Start");
    const auto results = requireResults(request, "Start");
    streams_ = readStreams(results.value(QStringLiteral("streams")));
    saveRestoreToken(results.value(QStringLiteral("restore_token")).toString());
    if (streams_.empty()) {
        throw std::runtime_error("the screen-cast portal shared no screens");
    }
}

QString PortalScreenCast::readRestoreToken() const {
    std::ifstream file{restoreTokenFile_};
    std::string token;
    std::getline(file, token);
    return QString::fromStdString(token);
}

void PortalScreenCast::saveRestoreToken(const QString& token) const {
    if (token.isEmpty()) {
        return;
    }
    std::filesystem::create_directories(restoreTokenFile_.parent_path());
    std::ofstream{restoreTokenFile_} << token.toStdString() << '\n';
}

}  // namespace screenlingo::wayland
