#ifndef P2PSIM_SIMULATOR_HPP
#define P2PSIM_SIMULATOR_HPP

#include "clock.hpp"
#include "node.hpp"
#include "network.hpp"
#include <vector>
#include <memory>
#include <random>
#include <queue>
#include <functional>

namespace p2psim {

struct Event {
    enum class Type {
        STATE_CHANGE,
        MESSAGE_DELIVERY,
        PROCESS_QUEUE  // Process pending message queue for rate-limited node
    };

    Type type;
    double time;
    int node_id;  // relevant node for STATE_CHANGE and PROCESS_QUEUE

    bool operator>(const Event& other) const {
        return time > other.time;
    }
};

struct Statistics {
    std::vector<double> latencies;  // all notification latencies
    int total_messages_sent = 0;
    int total_messages_dropped = 0;
    int total_state_changes = 0;
    double simulation_duration = 0;

    double avg_latency() const;
    double messages_per_minute() const;
};

class Simulator {
public:
    Simulator(int num_nodes, int buddies_per_node, double packet_loss_percent, uint32_t seed);

    void run(double duration_seconds);

    // Called by nodes to send messages
    void send_message(const Message& msg);

    // Record a latency measurement
    void record_latency(double latency);

    // Get statistics
    const Statistics& stats() const { return stats_; }

    // Get current simulation time
    double current_time() const { return clock_.now(); }

    // Schedule an event to process a node's pending queue
    void schedule_queue_processing(int node_id, double time);

private:
    void setup_buddies();
    void schedule_initial_events();
    void process_event(const Event& event);

    SimulatedClock clock_;
    Network network_;
    std::vector<std::unique_ptr<Node>> nodes_;
    std::priority_queue<Event, std::vector<Event>, std::greater<Event>> event_queue_;

    std::mt19937 rng_;
    int buddies_per_node_;
    Statistics stats_;

    // Track if a MESSAGE_DELIVERY event is already scheduled
    bool delivery_event_scheduled_ = false;
    double scheduled_delivery_time_ = -1.0;
};

}  // namespace p2psim

#endif  // P2PSIM_SIMULATOR_HPP
