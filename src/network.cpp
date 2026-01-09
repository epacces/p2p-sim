#include "network.hpp"

namespace p2psim {

Network::Network(double packet_loss_percent, std::mt19937& rng)
    : packet_loss_percent_(packet_loss_percent)
    , rng_(rng)
    , loss_dist_(0.0, 100.0)
    , messages_sent_(0)
    , messages_dropped_(0)
{
}

bool Network::send(const Message& msg) {
    messages_sent_++;

    // Simulate packet loss
    if (loss_dist_(rng_) < packet_loss_percent_) {
        messages_dropped_++;
        return false;
    }

    // Message not dropped, queue for delivery
    message_queue_.push(msg);
    return true;
}

double Network::next_delivery_time() const {
    if (message_queue_.empty()) {
        return -1.0;
    }
    return message_queue_.top().send_time;
}

Message Network::deliver_next() {
    Message msg = message_queue_.top();
    message_queue_.pop();
    return msg;
}

}  // namespace p2psim
