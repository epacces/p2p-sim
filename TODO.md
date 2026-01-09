# P2P Presence Simulator - Implementation Plan

## Overview
A simulator for simplified presence updates in a P2P network with C++ nodes and a Python wrapper for analysis/visualization.

## Architecture Decisions
- **Integration**: Pure C++ simulation with `extern "C"` API, Python calls via `ctypes` (no external dependencies)
- **Protocol**: Push-based - nodes broadcast state changes to all buddies
- **Buddy relationships**: Bidirectional (if A has B as buddy, B has A)
- **Recovery behavior**: Nodes re-announce presence when transitioning OFFLINE → ONLINE
- **Dependencies**: C++ uses only standard library; Python uses only stdlib + matplotlib for plotting

---

## Phase 1: Core C++ Infrastructure

### 1.1 Project Setup
- [ ] Create Makefile for building shared library (.so/.dylib)
- [ ] Set up directory structure (`src/`, `include/`, `python/`, `tests/`)
- [ ] Define C API header (`include/api.h`) with `extern "C"` functions

### 1.2 Time Management
- [ ] Implement `SimulatedClock` class
  - Tracks current simulated time (in seconds)
  - Provides `advance(seconds)` method
  - No real-time delays - pure computation

### 1.3 Message System
- [ ] Define `Message` struct
  - Source node ID
  - Destination node ID
  - Payload (presence state)
  - Timestamp (send time)
- [ ] Implement `MessageQueue` class
  - Priority queue ordered by delivery time
  - Support for packet loss simulation

---

## Phase 2: Node Implementation (C++)

### 2.1 Node Class
- [ ] Implement `Node` class with:
  - Unique node ID
  - Current presence state (ONLINE/OFFLINE)
  - List of buddy IDs
  - Map of buddy states (what this node believes about buddies)
  - Message send counter (for rate limiting)
  - Last state change timestamp

### 2.2 Node Behavior
- [ ] Implement state change logic
  - Random initial state
  - Sleep duration: random 0-4000 seconds
  - Toggle state after sleep
- [ ] Implement presence broadcast
  - Send message to all buddies on state change
  - Re-announce when transitioning OFFLINE → ONLINE
  - Respect rate limit: max 5 messages per simulated minute
- [ ] Implement message receiving
  - Update buddy state map when presence message arrives
  - Track latency (time between change and notification)

### 2.3 Rate Limiting
- [ ] Implement sliding window rate limiter
  - Track message timestamps in rolling 60-second window
  - Queue messages if rate limit exceeded
  - Process queued messages when capacity available

---

## Phase 3: Simulator Implementation (C++)

### 3.1 Network Simulation
- [ ] Implement `Network` class
  - Configurable packet loss percentage (default 5%)
  - Message routing between nodes
  - Random packet drop based on loss rate

### 3.2 Simulator Core
- [ ] Implement `Simulator` class
  - Node collection management
  - Buddy relationship setup (bidirectional, random selection)
  - Event-driven simulation loop
  - Simulated time advancement

### 3.3 Event System
- [ ] Implement event-driven architecture
  - Event types: STATE_CHANGE, MESSAGE_DELIVERY, RATE_LIMIT_RESET
  - Priority queue of events sorted by time
  - Process events in chronological order

### 3.4 Statistics Collection
- [ ] Track metrics:
  - Total messages sent
  - Presence change events
  - Notification latencies (per buddy notification)
  - Messages dropped due to packet loss
  - Messages delayed due to rate limiting

---

## Phase 4: C API & Python Integration

### 4.1 C API (extern "C")
- [ ] Define C-compatible interface in `api.h`:
  ```c
  // Opaque handle
  typedef void* SimulatorHandle;

  // Lifecycle
  SimulatorHandle sim_create(int num_nodes, int buddies_per_node,
                              double packet_loss_pct, uint32_t seed);
  void sim_destroy(SimulatorHandle handle);

  // Execution
  void sim_run(SimulatorHandle handle, int duration_seconds);

  // Results
  double sim_get_avg_latency(SimulatorHandle handle);
  double sim_get_messages_per_minute(SimulatorHandle handle);
  int sim_get_total_messages(SimulatorHandle handle);
  int sim_get_dropped_messages(SimulatorHandle handle);

  // Latency distribution (for histograms)
  int sim_get_latency_count(SimulatorHandle handle);
  void sim_get_latencies(SimulatorHandle handle, double* out_array);
  ```

### 4.2 Python Wrapper (ctypes)
- [ ] Create `p2psim` Python module using only `ctypes`
- [ ] Implement `SimulatorConfig` dataclass
  - `num_nodes`: int (default 1000)
  - `buddies_per_node`: int (default 20)
  - `packet_loss_percent`: float (default 5.0)
  - `simulation_duration_seconds`: int
  - `seed`: int (for reproducibility)
- [ ] Implement `SimulationResults` dataclass
  - `avg_presence_latency`: float (seconds)
  - `messages_per_minute`: float
  - `total_messages_sent`: int
  - `total_messages_dropped`: int
  - `latencies`: list[float] (raw data for analysis)
- [ ] Implement `Simulator` Python class wrapping the C API

---

## Phase 5: Analysis & Visualization (Python)

### 5.1 Results Analysis
- [ ] Compute statistics:
  - Average notification latency
  - Latency percentiles (p50, p90, p99)
  - Message throughput over time
  - Packet loss impact analysis

### 5.2 Visualization
- [ ] Create plotting functions using matplotlib:
  - Latency distribution histogram
  - Messages per minute over time
  - State change timeline (sample of nodes)

### 5.3 CLI Interface
- [ ] Create `main.py` entry point
  - Command-line argument parsing (argparse)
  - Output results to console
  - Generate plots on request (--plot flag)

---

## Phase 6: Testing & Validation

### 6.1 Unit Tests (C++)
- [ ] Test Node state transitions
- [ ] Test rate limiting logic
- [ ] Test message queue ordering
- [ ] Test buddy relationship setup

### 6.2 Integration Tests (Python)
- [ ] Test small network (10 nodes)
- [ ] Verify bidirectional buddy relationships
- [ ] Verify packet loss rate matches configuration
- [ ] Verify rate limit enforcement

### 6.3 Validation
- [ ] Run with reference parameters (1000 nodes, 20 buddies, 5% loss)
- [ ] Verify 100% CPU usage (simulated time, no sleeps)
- [ ] Validate output metrics are reasonable

---

## File Structure
```
p2psim/
├── Makefile
├── include/
│   ├── api.h             # C API (extern "C") for Python
│   ├── node.hpp
│   ├── message.hpp
│   ├── network.hpp
│   ├── simulator.hpp
│   └── clock.hpp
├── src/
│   ├── api.cpp           # C API implementation
│   ├── node.cpp
│   ├── network.cpp
│   └── simulator.cpp
├── python/
│   ├── p2psim/
│   │   ├── __init__.py
│   │   ├── wrapper.py    # ctypes wrapper
│   │   ├── config.py
│   │   ├── results.py
│   │   └── plotting.py
│   └── main.py
├── tests/
│   ├── test_node.cpp
│   └── test_simulator.py
├── REQUIREMENTS.md
└── TODO.md
```

---

## Configuration Defaults
| Parameter | Default Value |
|-----------|---------------|
| Number of nodes | 1000 |
| Buddies per node | 20 |
| Packet loss | 5% |
| Max messages/minute | 5 |
| State change interval | 0-4000 seconds |

---

## Expected Output
1. **Average presence latency**: Time between node state change and buddy notification
2. **Messages per minute**: Network-wide message throughput

---

## Build & Run
```bash
# Build the shared library
make

# Run simulation
python python/main.py --nodes 1000 --buddies 20 --loss 5.0 --duration 10000

# Run with plots
python python/main.py --nodes 1000 --buddies 20 --loss 5.0 --duration 10000 --plot
```

---

## Notes
- All simulation runs in simulated time (no real delays)
- Single OS process: Python loads C++ shared library via ctypes
- OFFLINE state = network failure (node cannot send/receive)
- Bidirectional buddies ensure mutual presence tracking
- C++ core has zero external dependencies (standard library only)
- Python uses only stdlib + matplotlib (for optional plotting)
