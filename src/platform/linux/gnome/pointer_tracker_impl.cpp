#include "platform/linux/gnome/pointer_tracker_impl.h"

#include <QDBusConnection>
#include <QDBusMessage>

namespace screenlingo::gnome {

namespace {

constexpr qsizetype REPLY_FIELD_COUNT = 2;  // [x, y]

}  // namespace

std::optional<Point> PointerTrackerImpl::pointer() {
    const auto call = QDBusMessage::createMethodCall(
        QStringLiteral("org.gnome.Shell"), QStringLiteral("/org/screenlingo/WindowTracker"),
        QStringLiteral("org.screenlingo.WindowTracker1"), QStringLiteral("GetPointer"));
    const auto reply = QDBusConnection::sessionBus().call(call);
    const auto fields = reply.arguments();
    if (reply.type() != QDBusMessage::ReplyMessage || fields.size() != REPLY_FIELD_COUNT) {
        return std::nullopt;
    }
    return Point{.x = fields.at(0).toInt(), .y = fields.at(1).toInt()};
}

}  // namespace screenlingo::gnome
