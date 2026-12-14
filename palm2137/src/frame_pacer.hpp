#pragma once
#include <chrono>
#include <thread>

// Sleep before rendering. Keep the physics clock independent of presentation.
class FramePacer {
    using Clock = std::chrono::steady_clock;
    Clock::time_point next{};
public:
    void wait(bool enabled) {
        if (!enabled) { next = {}; return; }
        constexpr auto period = std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double>(1.0 / 30));
        auto now = Clock::now();
        if (now < next) std::this_thread::sleep_until(next);
        if (now >= next + period) next = now;
        next += period;
    }
};
