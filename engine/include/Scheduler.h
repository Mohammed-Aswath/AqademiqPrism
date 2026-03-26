// Purpose: Schedules pulse and stochastic spark events with global transport timing.
// Backend integration: Scheduler consumes mapped runtime parameters from engine control state.
#pragma once

#include <random>

namespace aqp {

struct SchedulerFrameEvents {
    bool pulseTrigger = false;
    bool sparkTrigger = false;
};

class Scheduler {
public:
    explicit Scheduler(float sampleRate);

    void setSampleRate(float sampleRate);
    void setBpm(float bpm);
    void setSparkDensity(float density);
    void setRhythmicComplexity(float complexity);

    SchedulerFrameEvents tick();

private:
    void scheduleNextSpark();

    float sampleRate_;
    float bpm_ = 60.0f;
    float sparkDensity_ = 0.35f;
    float rhythmicComplexity_ = 0.3f;

    double sampleCounter_ = 0.0;
    double lastPulseSample_ = 0.0;
    double nextSparkSample_ = 0.0;

    std::mt19937 rng_;
    std::uniform_real_distribution<float> sparkDelaySeconds_{3.0f, 12.0f};
    std::uniform_real_distribution<float> probability_{0.0f, 1.0f};
};

} // namespace aqp
