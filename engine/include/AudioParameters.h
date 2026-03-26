// Purpose: Shared adaptive parameter model and smoothing for real-time audio.
// Backend integration: Parameters are fed from API bridge control packets.
#pragma once

#include <algorithm>
#include <atomic>

namespace aqp {

struct ControlParameters {
    std::atomic<float> energy{0.5f};
    std::atomic<float> circadian{0.5f};
    std::atomic<float> heartRate{70.0f};
    std::atomic<float> weather{0.2f};
    std::atomic<float> movement{0.3f};
};

struct MappedParameters {
    float gain = 0.75f;
    float cutoffHz = 10000.0f;
    float bpm = 60.0f;
    float reverbWet = 0.2f;
    float sparkDensity = 0.35f;
    float rhythmicComplexity = 0.3f;
};

inline float clamp01(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

inline MappedParameters mapControlToAudio(const ControlParameters& control) {
    const float circadian = clamp01(control.circadian.load());
    const float energy = clamp01(control.energy.load());
    const float weather = clamp01(control.weather.load());
    const float movement = clamp01(control.movement.load());
    const float heartRate = std::clamp(control.heartRate.load(), 40.0f, 120.0f);

    MappedParameters mapped;
    mapped.cutoffHz = 500.0f + (20000.0f - 500.0f) * (1.0f - circadian);
    mapped.bpm = std::clamp(heartRate - 10.0f, 40.0f, 140.0f);
    mapped.gain = 0.5f + energy * 0.5f;
    mapped.reverbWet = 0.1f + weather * 0.6f;
    mapped.sparkDensity = 0.1f + energy * 0.8f;
    mapped.rhythmicComplexity = movement;
    return mapped;
}

class SmoothedValue {
public:
    void setInstant(float value) {
        current_ = value;
        target_ = value;
    }

    void setTarget(float value) {
        target_ = value;
    }

    float process(float step) {
        const float t = std::clamp(step, 0.0f, 1.0f);
        current_ += (target_ - current_) * t;
        return current_;
    }

    float current() const {
        return current_;
    }

private:
    float current_ = 0.0f;
    float target_ = 0.0f;
};

} // namespace aqp
