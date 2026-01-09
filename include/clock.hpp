#ifndef P2PSIM_CLOCK_HPP
#define P2PSIM_CLOCK_HPP

#include <cstdint>

namespace p2psim {

class SimulatedClock {
public:
    SimulatedClock() : current_time_(0) {}

    double now() const { return current_time_; }

    void advance(double seconds) {
        current_time_ += seconds;
    }

    void set(double time) {
        current_time_ = time;
    }

private:
    double current_time_;  // in seconds
};

}  // namespace p2psim

#endif  // P2PSIM_CLOCK_HPP
