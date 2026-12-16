#include "platform/linux/wayland/portal_request.h"

#include <QDBusConnection>
#include <QUuid>

namespace screenlingo::wayland {

namespace {

constexpr uint kResponseSuccess = 0;

// The portal derives the request path from our bus name and the token.
QString requestPath(const QString& token) {
    QString sender = QDBusConnection::sessionBus().baseService().mid(1);
    sender.replace('.', '_');
    return QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
}

}  // namespace

PortalRequest::PortalRequest()
    : token_(QStringLiteral("screenlingo_") + QUuid::createUuid().toString(QUuid::Id128)) {
    QDBusConnection::sessionBus().connect(
        QStringLiteral("org.freedesktop.portal.Desktop"), requestPath(token_),
        QStringLiteral("org.freedesktop.portal.Request"), QStringLiteral("Response"), this,
        SLOT(onResponse(uint, QVariantMap)));
}

std::optional<QVariantMap> PortalRequest::waitForResults() {
    loop_.exec();
    return results_;
}

void PortalRequest::onResponse(uint response, const QVariantMap& results) {
    response_ = response;
    if (response == kResponseSuccess) {
        results_ = results;
    }
    loop_.quit();
}

}  // namespace screenlingo::wayland
