#pragma once

#include <functional>

#include "thread_wrapper.hpp"
#include "client_request.hpp"
#include "client_request.hpp"
#include "fifo_sequencer.hpp"

namespace sigmax{
    class OrderServer{
    private:
        const std::string iface_;
        const int port_{0};
    };
}
