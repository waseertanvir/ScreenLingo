#pragma once

#include <xcb/xcb.h>

#include <cstdlib>
#include <memory>
#include <string_view>

namespace screenlingo::x11 {

// xcb replies are malloc'd and must be freed.
struct ReplyDeleter {
    void operator()(void* reply) const { std::free(reply); }  // NOLINT(*-no-malloc,*-owning-memory)
};
template <typename Reply>
using ReplyHandle = std::unique_ptr<Reply, ReplyDeleter>;

// One connection to the X server and its first screen.
class Connection {
public:
    Connection();

    [[nodiscard]] xcb_connection_t* get() const { return connection_.get(); }
    [[nodiscard]] xcb_window_t root() const { return screen_->root; }
    [[nodiscard]] const xcb_screen_t& screen() const { return *screen_; }

    [[nodiscard]] xcb_atom_t atom(std::string_view name) const;

private:
    struct Disconnect {
        void operator()(xcb_connection_t* connection) const { xcb_disconnect(connection); }
    };

    std::unique_ptr<xcb_connection_t, Disconnect> connection_;
    const xcb_screen_t* screen_ = nullptr;
};

}  // namespace screenlingo::x11
