#pragma once

#include <QEventLoop>
#include <QObject>
#include <QVariantMap>

#include <optional>

namespace screenlingo::wayland {

// Portal methods answer through a separate Request object that emits one
// Response signal. This waits for it; the subscription has to exist before
// the method is called, so construct it first.
class PortalRequest : public QObject {
    Q_OBJECT

public:
    PortalRequest();

    // The token to pass as handle_token in the method's options.
    [[nodiscard]] const QString& token() const { return token_; }

    // Waits for the response. Returns nothing if the user cancelled or the
    // portal reported an error.
    std::optional<QVariantMap> waitForResults();

    // 0 success, 1 cancelled by the user, 2 any other failure.
    [[nodiscard]] uint response() const { return response_; }

private:
    Q_SLOT void onResponse(uint response, const QVariantMap& results);

    QString token_;
    uint response_ = 2;
    QEventLoop loop_;
    std::optional<QVariantMap> results_;
};

}  // namespace screenlingo::wayland
