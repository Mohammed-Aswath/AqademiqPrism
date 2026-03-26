// Purpose: Real-time generative stem synthesis for pad, texture, pulse, and spark layers.
// Backend integration: Layer behavior is controlled by mapped parameters from API-fed controls.
#pragma once

#include <array>
#include <random>
#include <vector>

namespace aqp {

struct MappedParameters;
struct SchedulerFrameEvents;

struct LayerFrame {
    float baseL = 0.0f;
    float baseR = 0.0f;
    float sparkL = 0.0f;
    float sparkR = 0.0f;
};

class StemManager {
public:
    explicit StemManager(float sampleRate);

    void setSampleRate(float sampleRate);
    LayerFrame render(const MappedParameters& params, const SchedulerFrameEvents& events);

private:
    struct SparkVoice {
        float freq = 440.0f;
        float phase = 0.0f;
        float env = 0.0f;
        float pan = 0.0f;
        float release = 0.9995f;
        bool active = false;
    };

    float renderPad();
    float renderTexture();
    float renderPulse(const MappedParameters& params, bool trigger);
    void maybeTriggerSpark(const MappedParameters& params, bool trigger);
    void updateSparkPanLfo();

    float sampleRate_;
    float sampleTime_;

    float padPhaseA_ = 0.0f;
    float padPhaseB_ = 0.0f;
    float pulsePhase_ = 0.0f;
    float pulseEnv_ = 0.0f;

    float pinkState0_ = 0.0f;
    float pinkState1_ = 0.0f;
    float brownState_ = 0.0f;

    float sparkPanLfoPhase_ = 0.0f;

    std::vector<SparkVoice> sparkVoices_;
    std::mt19937 rng_;
    std::uniform_real_distribution<float> unit_{0.0f, 1.0f};

    std::array<float, 10> pentatonicHz_;
};

} // namespace aqp
