#include "timeline.hpp"

uint64_t Timeline::rdtsc() {
    return static_cast<uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count());
}

int64_t Timeline::getCurrentSystemTime() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

Timeline::Timeline(Timeline* anchor_timeline, int64_t tic_value)
    : start_time(0),
      elapsed_paused_time(0),
      last_paused_time(0),
      tic(1),
      paused(false),
      anchor(nullptr) {
    reset(anchor_timeline, tic_value);
}

int64_t Timeline::getTime() {
    std::lock_guard<std::mutex> lock(m);
    if (paused) {
        return (last_paused_time - start_time - elapsed_paused_time) / tic;
    }
    int64_t current_time = anchor ? anchor->getTime() : getCurrentSystemTime();
    int64_t elapsed_time = current_time - start_time - elapsed_paused_time;
    return elapsed_time / tic;
}

void Timeline::pause() {
    std::lock_guard<std::mutex> lock(m);
    if (!paused) {
        paused = true;
        last_paused_time = anchor ? anchor->getTime() : getCurrentSystemTime();
    }
}

void Timeline::unpause() {
    std::lock_guard<std::mutex> lock(m);
    if (paused) {
        paused = false;
        int64_t current_time = anchor ? anchor->getTime() : getCurrentSystemTime();
        elapsed_paused_time += current_time - last_paused_time;
    }
}

void Timeline::changeTic(int new_tic) {
    std::lock_guard<std::mutex> lock(m);
    tic = new_tic;
}

bool Timeline::isPaused() {
    std::lock_guard<std::mutex> lock(m);
    return paused;
}

void Timeline::reset(Timeline* anchor_timeline, int64_t tic_value) {
    std::lock_guard<std::mutex> lock(m);
    anchor = anchor_timeline == this ? nullptr : anchor_timeline;
    tic = tic_value <= 0 ? 1 : tic_value;
    paused = false;
    elapsed_paused_time = 0;
    last_paused_time = 0;
    start_time = anchor ? anchor->getTime() : getCurrentSystemTime();
}

int64_t Timeline::getTic() {
    std::lock_guard<std::mutex> lock(m);
    return tic;
}

int64_t Timeline::getAnchorTic() {
    std::lock_guard<std::mutex> lock(m);
    return anchor ? anchor->getAnchorTic() : tic;
}

int64_t Timeline::getStartTime() {
    std::lock_guard<std::mutex> lock(m);
    return start_time;
}
