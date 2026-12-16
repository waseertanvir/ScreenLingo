#include "platform/linux/gnome/window_tracker_impl.h"

#include <QDBusConnection>
#include <QDBusMessage>

namespace screenlingo::gnome {

namespace {

// [found, appId, x, y, width, height]
constexpr qsizetype REPLY_FIELD_COUNT = 6;

// A plain method call rather than QDBusInterface, which is tied to the thread
// that created it; scans run on a worker thread.
QDBusMessage callGetActiveWindow() {
    const auto call = QDBusMessage::createMethodCall(
        QStringLiteral("org.gnome.Shell"), QStringLiteral("/org/screenlingo/WindowTracker"),
        QStringLiteral("org.screenlingo.WindowTracker1"), QStringLiteral("GetActiveWindow"));
    return QDBusConnection::sessionBus().call(call);
}

bool isValidReply(const QDBusMessage& reply) {
    return reply.type() == QDBusMessage::ReplyMessage &&
           reply.arguments().size() == REPLY_FIELD_COUNT;
}

}  // namespace

bool WindowTrackerImpl::available() {
    return isValidReply(callGetActiveWindow());
}

std::optional<WindowInfo> WindowTrackerImpl::activeWindow() {
    const auto reply = callGetActiveWindow();
    if (!isValidReply(reply)) {
        return std::nullopt;
    }
    const auto fields = reply.arguments();
    if (!fields.at(0).toBool()) {
        return std::nullopt;
    }
    return WindowInfo{.appId = fields.at(1).toString().toStdString(),
                      .bounds = {.x = fields.at(2).toInt(),
                                 .y = fields.at(3).toInt(),
                                 .width = fields.at(4).toInt(),
                                 .height = fields.at(5).toInt()}};
}

}  // namespace screenlingo::gnome
