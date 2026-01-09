#include "api.h"
#include "simulator.hpp"
#include <cstring>

extern "C" {

SimulatorHandle sim_create(int num_nodes, int buddies_per_node,
                           double packet_loss_percent, uint32_t seed) {
    try {
        auto* sim = new p2psim::Simulator(num_nodes, buddies_per_node, packet_loss_percent, seed);
        return static_cast<SimulatorHandle>(sim);
    } catch (...) {
        return nullptr;
    }
}

void sim_destroy(SimulatorHandle handle) {
    if (handle) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        delete sim;
    }
}

void sim_run(SimulatorHandle handle, double duration_seconds) {
    if (handle) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        sim->run(duration_seconds);
    }
}

double sim_get_avg_latency(SimulatorHandle handle) {
    if (handle) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        return sim->stats().avg_latency();
    }
    return 0.0;
}

double sim_get_messages_per_minute(SimulatorHandle handle) {
    if (handle) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        return sim->stats().messages_per_minute();
    }
    return 0.0;
}

int sim_get_total_messages(SimulatorHandle handle) {
    if (handle) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        return sim->stats().total_messages_sent;
    }
    return 0;
}

int sim_get_dropped_messages(SimulatorHandle handle) {
    if (handle) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        return sim->stats().total_messages_dropped;
    }
    return 0;
}

int sim_get_total_state_changes(SimulatorHandle handle) {
    if (handle) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        return sim->stats().total_state_changes;
    }
    return 0;
}

int sim_get_latency_count(SimulatorHandle handle) {
    if (handle) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        return static_cast<int>(sim->stats().latencies.size());
    }
    return 0;
}

void sim_get_latencies(SimulatorHandle handle, double* out_array) {
    if (handle && out_array) {
        auto* sim = static_cast<p2psim::Simulator*>(handle);
        const auto& latencies = sim->stats().latencies;
        std::memcpy(out_array, latencies.data(), latencies.size() * sizeof(double));
    }
}

}  // extern "C"
