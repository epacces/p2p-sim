#ifndef P2PSIM_NETWORK_HPP
#define P2PSIM_NETWORK_HPP

#include "message.hpp"
#include <queue>
#include <vector>
#include <random>
#include <functional>

namespace p2psim {

class Network {
public:
    Network(double packet_loss_percent, std::mt19937& rng);

    // Send a message through the network
    // Returns true if message was queued (not dropped due to packet loss)
    bool send(const Message& msg);

    // Check if there are messages ready to be delivered
    bool has_pending_messages() const { return !message_queue_.empty(); }

    // Get the next message delivery time
    double next_delivery_time() const;

    // Deliver the next message (removes from queue)
    Message deliver_next();

    // Statistics
    int messages_sent() const { return messages_sent_; }
    int messages_dropped() const { return messages_dropped_; }

private:
    double packet_loss_percent_;
    std::mt19937& rng_;
    std::uniform_real_distribution<double> loss_dist_;

    // Priority queue: smallest send_time first
    std::priority_queue<Message, std::vector<Message>, std::greater<Message>> message_queue_;

    int messages_sent_;
    int messages_dropped_;
};

}  // namespace p2psim

#endif  // P2PSIM_NETWORK_HPP
