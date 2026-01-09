#include "node.hpp"
#include "simulator.hpp"
#include <algorithm>

namespace p2psim {

Node::Node(int id, std::mt19937& rng)
    : id_(id)
    , state_(PresenceState::OFFLINE)
    , rng_(rng)
    , sleep_dist_(0.0, MAX_SLEEP_TIME)
    , next_state_change_time_(0.0)
    , pending_state_change_time_(0.0)
{
    // Random initial state
    std::uniform_int_distribution<int> state_dist(0, 1);
    state_ = static_cast<PresenceState>(state_dist(rng_));
}

void Node::add_buddy(int buddy_id) {
    if (buddy_id != id_) {
        buddies_.push_back(buddy_id);
        // Initialize buddy state as unknown (assume OFFLINE)
        buddy_states_[buddy_id] = PresenceState::OFFLINE;
    }
}

double Node::schedule_next_state_change(double current_time) {
    double sleep_duration = sleep_dist_(rng_);
    next_state_change_time_ = current_time + sleep_duration;
    return next_state_change_time_;
}

void Node::change_state(double current_time, Simulator& sim) {
    // Toggle state
    PresenceState old_state = state_;
    state_ = (state_ == PresenceState::ONLINE) ? PresenceState::OFFLINE : PresenceState::ONLINE;

    // If we just came online, or we're going offline, notify buddies
    // (When going offline, we send the notification before "disconnecting")
    // Re-announce when coming back online
    if (old_state == PresenceState::OFFLINE || state_ == PresenceState::OFFLINE) {
        send_presence_to_buddies(current_time, current_time, sim);
    }
}

void Node::send_presence_to_buddies(double current_time, double state_change_time, Simulator& sim) {
    // Cannot send if offline (but we can send the "going offline" message right before)
    // The state hasn't changed yet when we're notifying about going offline

    pending_state_change_time_ = state_change_time;

    for (int buddy_id : buddies_) {
        if (can_send(current_time)) {
            Message msg;
            msg.source_id = id_;
            msg.dest_id = buddy_id;
            msg.state = state_;
            msg.send_time = current_time;
            msg.state_change_time = state_change_time;

            sim.send_message(msg);
            send_times_.push_back(current_time);
        } else {
            // Queue for later
            pending_notifications_.push(buddy_id);
        }
    }

    // If we have pending notifications, schedule queue processing
    if (!pending_notifications_.empty()) {
        // Schedule for when we'll have capacity (after oldest message expires from window)
        clean_old_send_times(current_time);
        if (!send_times_.empty()) {
            double next_available = send_times_.front() + RATE_LIMIT_WINDOW;
            // Only schedule if it's in the future (avoid infinite loop at same time)
            if (next_available > current_time) {
                sim.schedule_queue_processing(id_, next_available);
            }
        }
    }
}

void Node::receive_presence(const Message& msg, double current_time, Simulator& sim) {
    // Update our knowledge of buddy's state
    buddy_states_[msg.source_id] = msg.state;

    // Record latency
    double latency = current_time - msg.state_change_time;
    sim.record_latency(latency);
}

void Node::process_message_queue(double current_time, Simulator& sim) {
    // Cannot send if offline
    if (state_ == PresenceState::OFFLINE) {
        return;
    }

    while (!pending_notifications_.empty() && can_send(current_time)) {
        int buddy_id = pending_notifications_.front();
        pending_notifications_.pop();

        Message msg;
        msg.source_id = id_;
        msg.dest_id = buddy_id;
        msg.state = state_;
        msg.send_time = current_time;
        msg.state_change_time = pending_state_change_time_;

        sim.send_message(msg);
        send_times_.push_back(current_time);
    }

    // If still have pending, reschedule
    if (!pending_notifications_.empty()) {
        clean_old_send_times(current_time);
        if (!send_times_.empty()) {
            double next_available = send_times_.front() + RATE_LIMIT_WINDOW;
            // Only schedule if it's in the future (avoid infinite loop at same time)
            if (next_available > current_time) {
                sim.schedule_queue_processing(id_, next_available);
            }
        }
    }
}

PresenceState Node::get_buddy_state(int buddy_id) const {
    auto it = buddy_states_.find(buddy_id);
    if (it != buddy_states_.end()) {
        return it->second;
    }
    return PresenceState::OFFLINE;  // Unknown = assume offline
}

bool Node::can_send(double current_time) {
    clean_old_send_times(current_time);
    return static_cast<int>(send_times_.size()) < MAX_MESSAGES_PER_MINUTE;
}

void Node::clean_old_send_times(double current_time) {
    double cutoff = current_time - RATE_LIMIT_WINDOW;
    send_times_.erase(
        std::remove_if(send_times_.begin(), send_times_.end(),
                      [cutoff](double t) { return t <= cutoff; }),
        send_times_.end()
    );
}

}  // namespace p2psim
