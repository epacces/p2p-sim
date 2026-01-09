#include "simulator.hpp"
#include <algorithm>
#include <numeric>
#include <set>

namespace p2psim {

double Statistics::avg_latency() const {
    if (latencies.empty()) {
        return 0.0;
    }
    double sum = std::accumulate(latencies.begin(), latencies.end(), 0.0);
    return sum / static_cast<double>(latencies.size());
}

double Statistics::messages_per_minute() const {
    if (simulation_duration <= 0) {
        return 0.0;
    }
    double minutes = simulation_duration / 60.0;
    return static_cast<double>(total_messages_sent) / minutes;
}

Simulator::Simulator(int num_nodes, int buddies_per_node, double packet_loss_percent, uint32_t seed)
    : network_(packet_loss_percent, rng_)
    , rng_(seed)
    , buddies_per_node_(buddies_per_node)
{
    // Create nodes
    nodes_.reserve(num_nodes);
    for (int i = 0; i < num_nodes; i++) {
        nodes_.push_back(std::make_unique<Node>(i, rng_));
    }

    // Set up buddy relationships
    setup_buddies();
}

void Simulator::setup_buddies() {
    int num_nodes = static_cast<int>(nodes_.size());
    if (num_nodes <= 1) return;

    // For each node, randomly select buddies
    // Buddy relationships are bidirectional
    std::set<std::pair<int, int>> existing_pairs;

    for (int i = 0; i < num_nodes; i++) {
        // Count how many buddies this node already has
        int current_buddies = static_cast<int>(nodes_[i]->buddies().size());
        int needed = buddies_per_node_ - current_buddies;

        if (needed <= 0) continue;

        // Create list of potential buddies (not self, not already a buddy)
        std::vector<int> potential;
        for (int j = 0; j < num_nodes; j++) {
            if (j == i) continue;

            // Check if already buddies
            auto pair = std::minmax(i, j);
            if (existing_pairs.find(pair) != existing_pairs.end()) continue;

            // Check if potential buddy has room
            if (static_cast<int>(nodes_[j]->buddies().size()) >= buddies_per_node_) continue;

            potential.push_back(j);
        }

        // Shuffle and take first 'needed' elements
        std::shuffle(potential.begin(), potential.end(), rng_);
        int to_add = std::min(needed, static_cast<int>(potential.size()));

        for (int k = 0; k < to_add; k++) {
            int buddy_id = potential[k];

            // Add bidirectional relationship
            nodes_[i]->add_buddy(buddy_id);
            nodes_[buddy_id]->add_buddy(i);

            auto pair = std::minmax(i, buddy_id);
            existing_pairs.insert(pair);
        }
    }
}

void Simulator::schedule_initial_events() {
    // Schedule initial state change for each node
    for (auto& node : nodes_) {
        double change_time = node->schedule_next_state_change(0.0);

        Event event;
        event.type = Event::Type::STATE_CHANGE;
        event.time = change_time;
        event.node_id = node->id();
        event_queue_.push(event);
    }
}

void Simulator::run(double duration_seconds) {
    clock_.set(0.0);
    schedule_initial_events();

    while (!event_queue_.empty()) {
        Event event = event_queue_.top();

        // Stop if we've exceeded simulation duration
        if (event.time > duration_seconds) {
            break;
        }

        event_queue_.pop();
        clock_.set(event.time);
        process_event(event);
    }

    // Collect final statistics
    stats_.simulation_duration = duration_seconds;
    stats_.total_messages_sent = network_.messages_sent();
    stats_.total_messages_dropped = network_.messages_dropped();
}

void Simulator::process_event(const Event& event) {
    switch (event.type) {
        case Event::Type::STATE_CHANGE: {
            Node* node = nodes_[event.node_id].get();
            node->change_state(clock_.now(), *this);
            stats_.total_state_changes++;

            // Schedule next state change
            double next_time = node->schedule_next_state_change(clock_.now());
            Event next_event;
            next_event.type = Event::Type::STATE_CHANGE;
            next_event.time = next_time;
            next_event.node_id = event.node_id;
            event_queue_.push(next_event);
            break;
        }

        case Event::Type::MESSAGE_DELIVERY: {
            // Reset the scheduling flag
            delivery_event_scheduled_ = false;

            // Deliver all messages scheduled for this time
            while (network_.has_pending_messages() &&
                   network_.next_delivery_time() <= clock_.now()) {
                Message msg = network_.deliver_next();

                // Only deliver if destination is online
                Node* dest = nodes_[msg.dest_id].get();
                if (dest->state() == PresenceState::ONLINE) {
                    dest->receive_presence(msg, clock_.now(), *this);
                }
            }

            // Schedule next delivery if there are more messages
            if (network_.has_pending_messages()) {
                Event next_event;
                next_event.type = Event::Type::MESSAGE_DELIVERY;
                next_event.time = network_.next_delivery_time();
                next_event.node_id = -1;
                event_queue_.push(next_event);
                delivery_event_scheduled_ = true;
                scheduled_delivery_time_ = next_event.time;
            }
            break;
        }

        case Event::Type::PROCESS_QUEUE: {
            Node* node = nodes_[event.node_id].get();
            node->process_message_queue(clock_.now(), *this);
            break;
        }
    }
}

void Simulator::send_message(const Message& msg) {
    bool queued = network_.send(msg);

    if (queued) {
        // Only schedule a new delivery event if one isn't already scheduled
        // for this time or earlier
        if (!delivery_event_scheduled_ || msg.send_time < scheduled_delivery_time_) {
            Event event;
            event.type = Event::Type::MESSAGE_DELIVERY;
            event.time = msg.send_time;
            event.node_id = -1;
            event_queue_.push(event);
            delivery_event_scheduled_ = true;
            scheduled_delivery_time_ = msg.send_time;
        }
    }
}

void Simulator::record_latency(double latency) {
    stats_.latencies.push_back(latency);
}

void Simulator::schedule_queue_processing(int node_id, double time) {
    Event event;
    event.type = Event::Type::PROCESS_QUEUE;
    event.time = time;
    event.node_id = node_id;
    event_queue_.push(event);
}

}  // namespace p2psim
