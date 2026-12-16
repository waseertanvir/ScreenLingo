#pragma once

#include <QDBusInterface>
#include <QString>

#include <cstdint>
#include <filesystem>
#include <vector>

#include "core/geometry.h"
#include "platform/linux/unique_fd.h"

namespace screenlingo::wayland {

struct PortalStream {
    std::uint32_t nodeId = 0;
    Rect area{};  // the monitor's logical screen area
};

// A screen-cast session with xdg-desktop-portal covering every monitor.
// The first start asks the user which screens to share; the portal's restore
// token, kept in a file, lets later starts skip the dialog.
class PortalScreenCast {
public:
    explicit PortalScreenCast(std::filesystem::path restoreTokenFile);
    ~PortalScreenCast();

    PortalScreenCast(const PortalScreenCast&) = delete;
    PortalScreenCast& operator=(const PortalScreenCast&) = delete;
    PortalScreenCast(PortalScreenCast&&) = delete;
    PortalScreenCast& operator=(PortalScreenCast&&) = delete;

    [[nodiscard]] const std::vector<PortalStream>& streams() const { return streams_; }

    // A connection to PipeWire that can only see this session's streams.
    platform::UniqueFd openPipeWireRemote();

private:
    void createSession();
    void selectSources();
    void start();
    [[nodiscard]] QString readRestoreToken() const;
    void saveRestoreToken(const QString& token) const;

    QDBusInterface portal_;
    QString sessionHandle_;
    std::vector<PortalStream> streams_;
    std::filesystem::path restoreTokenFile_;
};

}  // namespace screenlingo::wayland
