#pragma once

#include <chrono>

namespace engine {

class FrameTimer {
public:
    FrameTimer() : m_last(std::chrono::steady_clock::now()) {}

    double deltaSeconds() {
        const auto now = std::chrono::steady_clock::now();
        const std::chrono::duration<double> dt = now - m_last;
        m_last = now;
        return dt.count();
    }

private:
    std::chrono::steady_clock::time_point m_last;
};

}  // namespace engine
