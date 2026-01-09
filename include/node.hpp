#ifndef P2PSIM_NODE_HPP
#define P2PSIM_NODE_HPP

#include "message.hpp"
#include <vector>
#include <unordered_map>
#include <queue>
#include <random>

namespace p2psim {

class Simulator;  // Forward declaration

class Node {
public:
    static constexpr int MAX_MESSAGES_PER_MINUTE = 5;
    static constexpr double RATE_LIMIT_WINDOW = 60.0;  // seconds
    static constexpr double MAX_SLEEP_TIME = 4000.0;   // seconds

    Node(int id, std::mt19937& rng);

    int id() const { return id_; }
    PresenceState state() const { return state_; }
    const std::vector<int>& buddies() const { return buddies_; }

    void add_buddy(int buddy_id);
    void set_state(PresenceState state) { state_ = state; }

    // Schedule the next state change, returns the time when it should happen
    double schedule_next_state_change(double current_time);

    // Called when it's time to change state
    void change_state(double current_time, Simulator& sim);

    // Receive a presence update from another node
    void receive_presence(const Message& msg, double current_time, Simulator& sim);

    // Process any queued messages (called when rate limit allows)
    void process_message_queue(double current_time, Simulator& sim);

    // Get buddy state as known by this node
    PresenceState get_buddy_state(int buddy_id) const;

    // Check if node can send a message (rate limiting)
    bool can_send(double current_time);

private:
    void send_presence_to_buddies(double current_time, double state_change_time, Simulator& sim);
    void clean_old_send_times(double current_time);

    int id_;
    PresenceState state_;
    std::vector<int> buddies_;
    std::unordered_map<int, PresenceState> buddy_states_;

    // Rate limiting
    std::vector<double> send_times_;  // timestamps of recent sends
    std::queue<int> pending_notifications_;  // buddy IDs waiting to be notified

    // RNG for sleep duration
    std::mt19937& rng_;
    std::uniform_real_distribution<double> sleep_dist_;

    double next_state_change_time_;
    double pending_state_change_time_;  // state change time for pending notifications
};

}  // namespace p2psim

#endif  // P2PSIM_NODE_HPP
