#ifndef P2PSIM_API_H
#define P2PSIM_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Opaque handle to simulator
typedef void* SimulatorHandle;

// Create a new simulator
// Returns NULL on failure
SimulatorHandle sim_create(int num_nodes, int buddies_per_node,
                           double packet_loss_percent, uint32_t seed);

// Destroy a simulator and free resources
void sim_destroy(SimulatorHandle handle);

// Run the simulation for the specified duration (in simulated seconds)
void sim_run(SimulatorHandle handle, double duration_seconds);

// Get average latency between state change and buddy notification (in seconds)
double sim_get_avg_latency(SimulatorHandle handle);

// Get messages sent per minute (network-wide)
double sim_get_messages_per_minute(SimulatorHandle handle);

// Get total number of messages sent
int sim_get_total_messages(SimulatorHandle handle);

// Get number of messages dropped due to packet loss
int sim_get_dropped_messages(SimulatorHandle handle);

// Get total number of state changes
int sim_get_total_state_changes(SimulatorHandle handle);

// Get number of latency samples collected
int sim_get_latency_count(SimulatorHandle handle);

// Copy latency samples to provided array (must be pre-allocated with sim_get_latency_count() elements)
void sim_get_latencies(SimulatorHandle handle, double* out_array);

#ifdef __cplusplus
}
#endif

#endif  // P2PSIM_API_H
