// Purpose: Implements transport clock and stochastic event scheduling.
// Backend integration: Feeds deterministic timing + probabilistic triggers from mapped controls.
#include "Scheduler.h"

#include <algorithm>
#include <cmath>

namespace aqp {

Scheduler::Scheduler(float sampleRate)
    : sampleRate_(sampleRate), rng_(std::random_device{}()) {
    scheduleNextSpark();
}

void Scheduler::setSampleRate(float sampleRate) {
    sampleRate_ = std::max(8000.0f, sampleRate);
}

void Scheduler::setBpm(float bpm) {
    bpm_ = std::clamp(bpm, 35.0f, 180.0f);
}

void Scheduler::setSparkDensity(float density) {
    sparkDensity_ = std::clamp(density, 0.0f, 1.0f);
}

void Scheduler::setRhythmicComplexity(float complexity) {
    rhythmicComplexity_ = std::clamp(complexity, 0.0f, 1.0f);
}

SchedulerFrameEvents Scheduler::tick() {
    SchedulerFrameEvents events;

    const double samplesPerBeat = sampleRate_ * (60.0 / std::max(1.0f, bpm_));
    const double subdivisionFactor = rhythmicComplexity_ < 0.35f ? 1.0 : (rhythmicComplexity_ < 0.7f ? 2.0 : 4.0);
    const double triggerPeriod = samplesPerBeat / subdivisionFactor;

    if ((sampleCounter_ - lastPulseSample_) >= triggerPeriod) {
        events.pulseTrigger = true;
        lastPulseSample_ = sampleCounter_;
    }

    if (sampleCounter_ >= nextSparkSample_) {
        const float threshold = 0.15f + sparkDensity_ * 0.85f;
        if (probability_(rng_) <= threshold) {
            events.sparkTrigger = true;
        }
        scheduleNextSpark();
    }

    sampleCounter_ += 1.0;
    return events;
}

void Scheduler::scheduleNextSpark() {
    const float delaySec = sparkDelaySeconds_(rng_);
    nextSparkSample_ = sampleCounter_ + static_cast<double>(delaySec * sampleRate_);
}

} // namespace aqp
