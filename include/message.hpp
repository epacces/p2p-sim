#ifndef P2PSIM_MESSAGE_HPP
#define P2PSIM_MESSAGE_HPP

#include <cstdint>

namespace p2psim {

enum class PresenceState {
    OFFLINE = 0,
    ONLINE = 1
};

struct Message {
    int source_id;
    int dest_id;
    PresenceState state;
    double send_time;      // when the message was sent
    double state_change_time;  // when the state actually changed (for latency calc)

    // For priority queue ordering (earlier delivery time = higher priority)
    bool operator>(const Message& other) const {
        return send_time > other.send_time;
    }
};

}  // namespace p2psim

#endif  // P2PSIM_MESSAGE_HPP
