#include "platform/linux/x11/connection.h"

#include <stdexcept>

namespace screenlingo::x11 {

Connection::Connection() : connection_(xcb_connect(nullptr, nullptr)) {
    if (xcb_connection_has_error(connection_.get()) != 0) {
        throw std::runtime_error("cannot connect to the X server");
    }
    screen_ = xcb_setup_roots_iterator(xcb_get_setup(connection_.get())).data;
    if (screen_ == nullptr) {
        throw std::runtime_error("the X server reports no screen");
    }
}

xcb_atom_t Connection::atom(std::string_view name) const {
    const auto cookie =
        xcb_intern_atom(get(), 0, static_cast<std::uint16_t>(name.size()), name.data());
    const ReplyHandle<xcb_intern_atom_reply_t> reply{xcb_intern_atom_reply(get(), cookie, nullptr)};
    return reply ? reply->atom : static_cast<xcb_atom_t>(XCB_ATOM_NONE);
}

}  // namespace screenlingo::x11
