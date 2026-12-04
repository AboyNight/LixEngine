#pragma once

#include <chrono>

namespace lix {

class Time {
public:
    static void beginFrame() {
        auto now = clock::now();
        s_delta = std::chrono::duration<float>(now - s_last).count();
        s_last = now;
        s_elapsed += s_delta;
        s_frames++;
        if (s_elapsed - s_lastFpsUpdate >= 0.5f) {
            s_fps = static_cast<float>(s_frames) / (s_elapsed - s_lastFpsUpdate);
            s_frames = 0;
            s_lastFpsUpdate = s_elapsed;
        }
    }

    static float deltaTime() { return s_delta; }
    static float elapsed()   { return s_elapsed; }
    static float fps()       { return s_fps; }

private:
    using clock = std::chrono::steady_clock;
    inline static clock::time_point s_last = clock::now();
    inline static float s_delta = 0.0f;
    inline static float s_elapsed = 0.0f;
    inline static float s_fps = 0.0f;
    inline static long long s_frames = 0;
    inline static float s_lastFpsUpdate = 0.0f;
};

} // namespace lix
