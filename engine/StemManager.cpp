// Purpose: Implements generative four-layer stem synthesis with pentatonic-safe harmony.
// Backend integration: Uses mapped runtime params from API controls for density, rhythm, and tone.
#include "StemManager.h"

#include <algorithm>
#include <cmath>

#include "AudioParameters.h"
#include "Scheduler.h"

namespace aqp {

namespace {
constexpr float kTwoPi = 6.28318530718f;
constexpr float kRootHz = 110.0f; // A2

float triangle(float phase) {
    const float wrapped = phase - std::floor(phase);
    return 4.0f * std::fabs(wrapped - 0.5f) - 1.0f;
}

float softClip(float x) {
    return std::tanh(x);
}

} // namespace

StemManager::StemManager(float sampleRate)
    : sampleRate_(sampleRate), sampleTime_(1.0f / sampleRate), rng_(std::random_device{}()) {
    // Pentatonic notes across two octaves to guarantee consonance.
    const std::array<int, 10> semitones = {0, 2, 4, 7, 9, 12, 14, 16, 19, 21};
    for (size_t i = 0; i < semitones.size(); ++i) {
        pentatonicHz_[i] = kRootHz * std::pow(2.0f, static_cast<float>(semitones[i]) / 12.0f);
    }
    sparkVoices_.resize(10);
}

void StemManager::setSampleRate(float sampleRate) {
    sampleRate_ = std::max(8000.0f, sampleRate);
    sampleTime_ = 1.0f / sampleRate_;
}

LayerFrame StemManager::render(const MappedParameters& params, const SchedulerFrameEvents& events) {
    maybeTriggerSpark(params, events.sparkTrigger);
    updateSparkPanLfo();

    const float pad = renderPad();
    const float texture = renderTexture();
    const float pulse = renderPulse(params, events.pulseTrigger);

    float sparkL = 0.0f;
    float sparkR = 0.0f;

    for (auto& voice : sparkVoices_) {
        if (!voice.active) {
            continue;
        }

        voice.phase += voice.freq * sampleTime_;
        if (voice.phase >= 1.0f) {
            voice.phase -= 1.0f;
        }

        const float s = std::sin(kTwoPi * voice.phase) * voice.env;
        voice.env *= voice.release;
        if (voice.env < 0.0004f) {
            voice.active = false;
        }

        // Layer pan with voice pan and global slow movement.
        const float pan = std::clamp(voice.pan + sparkPanLfoPhase_ * 0.35f, -1.0f, 1.0f);
        const float l = 0.5f * (1.0f - pan);
        const float r = 0.5f * (1.0f + pan);
        sparkL += s * l;
        sparkR += s * r;
    }

    LayerFrame frame;
    const float base = softClip(pad * 0.62f + texture * 0.14f + pulse * 0.28f);
    frame.baseL = base;
    frame.baseR = base;
    frame.sparkL = sparkL * 0.35f;
    frame.sparkR = sparkR * 0.35f;
    return frame;
}

float StemManager::renderPad() {
    // Stable harmonic drone built from root + fifth + octave-safe intervals.
    const float fifth = kRootHz * 1.5f;
    const float octave = kRootHz * 2.0f;

    padPhaseA_ += kRootHz * sampleTime_;
    padPhaseB_ += fifth * sampleTime_;
    if (padPhaseA_ >= 1.0f) {
        padPhaseA_ -= 1.0f;
    }
    if (padPhaseB_ >= 1.0f) {
        padPhaseB_ -= 1.0f;
    }

    const float s1 = std::sin(kTwoPi * padPhaseA_);
    const float s2 = triangle(padPhaseB_);

    static float octavePhase = 0.0f;
    octavePhase += octave * sampleTime_;
    if (octavePhase >= 1.0f) {
        octavePhase -= 1.0f;
    }
    const float s3 = std::sin(kTwoPi * octavePhase);

    return (s1 * 0.52f) + (s2 * 0.28f) + (s3 * 0.20f);
}

float StemManager::renderTexture() {
    const float white = unit_(rng_) * 2.0f - 1.0f;

    // Hybrid pink-brown background texture for ambient continuity.
    pinkState0_ = 0.997f * pinkState0_ + 0.03f * white;
    pinkState1_ = 0.985f * pinkState1_ + 0.015f * white;
    brownState_ += white * 0.0012f;
    brownState_ = std::clamp(brownState_, -1.0f, 1.0f);

    const float pink = (pinkState0_ + pinkState1_) * 0.5f;
    const float texture = (pink * 0.7f + brownState_ * 0.3f);
    return texture * 0.08f; // ~ -22 dB style bed
}

float StemManager::renderPulse(const MappedParameters& params, bool trigger) {
    if (trigger) {
        pulseEnv_ = 1.0f;
    }

    const float pulseFreq = 110.0f * (1.0f + params.rhythmicComplexity * 0.35f);
    pulsePhase_ += pulseFreq * sampleTime_;
    if (pulsePhase_ >= 1.0f) {
        pulsePhase_ -= 1.0f;
    }

    pulseEnv_ *= 0.9992f - (params.rhythmicComplexity * 0.0002f);
    const float carrier = std::sin(kTwoPi * pulsePhase_);
    return carrier * std::max(0.0f, pulseEnv_) * 0.45f;
}

void StemManager::maybeTriggerSpark(const MappedParameters& params, bool trigger) {
    if (!trigger) {
        return;
    }

    const float eventProbability = 0.2f + params.sparkDensity * 0.8f;
    if (unit_(rng_) > eventProbability) {
        return;
    }

    for (auto& voice : sparkVoices_) {
        if (voice.active) {
            continue;
        }

        const size_t idx = static_cast<size_t>(unit_(rng_) * static_cast<float>(pentatonicHz_.size() - 1));
        voice.freq = pentatonicHz_[idx];
        voice.phase = 0.0f;
        voice.env = 0.5f + unit_(rng_) * 0.4f;
        voice.pan = unit_(rng_) * 2.0f - 1.0f;
        voice.release = 0.9987f + unit_(rng_) * 0.0007f;
        voice.active = true;
        break;
    }
}

void StemManager::updateSparkPanLfo() {
    sparkPanLfoPhase_ += 0.03f * sampleTime_;
    if (sparkPanLfoPhase_ >= 1.0f) {
        sparkPanLfoPhase_ -= 1.0f;
    }
    sparkPanLfoPhase_ = std::sin(kTwoPi * sparkPanLfoPhase_);
}

} // namespace aqp
