#pragma once
#include <array>
#include <memory>

namespace rot {
struct Settings {
    int amp = 0;
    float input = 0, output = 0, on = 0, off = 0;
    std::array<float, 5> eq {}; // LOW, MID, HI, PRESENCE, RESONANCE (DEPTH)
    bool cabinet = true;
    float gain = 5.f; // Session setting, 0 to 10
    bool diMatch = false; // Blackstar session DI into EVH 5150 only
};

struct Peaks { float input = 0, output = 0; };

class Engine {
public:
    Engine();
    ~Engine();
    int prepare(double sampleRate);
    void reset() noexcept;
    Peaks process(float* const* audio, int channels, int count, const Settings&) noexcept;
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
