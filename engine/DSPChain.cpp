// Purpose: Implements smoothing-aware DSP chain for ambient rendering quality.
// Backend integration: Parameter targets are updated from mapped control values every frame.
#include "DSPChain.h"

#include <algorithm>
#include <cmath>
#include <fstream>

#include "AudioParameters.h"
#include "StemManager.h"

namespace aqp {

namespace {
constexpr float kPi = 3.14159265359f;

template <typename T, size_t N>
void setupDelayBank(std::array<T, N>& filters, const std::array<float, N>& baseMs, float sampleRate) {
    for (size_t i = 0; i < filters.size(); ++i) {
        const size_t samples = static_cast<size_t>((baseMs[i] * 0.001f) * sampleRate);
        filters[i].buffer.assign(std::max<size_t>(1, samples), 0.0f);
        filters[i].index = 0;
    }
}

} // namespace

DSPChain::DSPChain(float sampleRate) : sampleRate_(sampleRate) {
    setSampleRate(sampleRate_);
}

void DSPChain::setSampleRate(float sampleRate) {
    sampleRate_ = std::max(8000.0f, sampleRate);
    setupDelayBank(combL_, std::array<float, 4>{29.7f, 37.1f, 41.1f, 43.7f}, sampleRate_);
    setupDelayBank(combR_, std::array<float, 4>{30.3f, 36.7f, 40.5f, 44.9f}, sampleRate_);
    setupDelayBank(allPassL_, std::array<float, 2>{5.0f, 1.7f}, sampleRate_);
    setupDelayBank(allPassR_, std::array<float, 2>{5.3f, 1.9f}, sampleRate_);
}

bool DSPChain::loadImpulseResponse(const char* filePath) {
    if (filePath == nullptr) {
        return false;
    }

    std::ifstream input(filePath);
    if (!input.is_open()) {
        return false;
    }

    impulseResponse_.clear();
    impulseResponse_.reserve(4096);

    float sample = 0.0f;
    while (input >> sample) {
        impulseResponse_.push_back(sample);
        if (impulseResponse_.size() >= 4096) {
            break;
        }
    }

    if (impulseResponse_.empty()) {
        return false;
    }

    convRingL_.assign(impulseResponse_.size(), 0.0f);
    convRingR_.assign(impulseResponse_.size(), 0.0f);
    convWriteL_ = 0;
    convWriteR_ = 0;
    return true;
}

void DSPChain::process(const LayerFrame& inFrame, const MappedParameters& params, float& outL, float& outR) {
    // Smooth all key control parameters to avoid abrupt artifacts.
    gainCurrent_ += (params.gain - gainCurrent_) * 0.0015f;
    cutoffCurrent_ += (params.cutoffHz - cutoffCurrent_) * 0.0012f;
    wetCurrent_ += (params.reverbWet - wetCurrent_) * 0.0015f;

    sparkPanLfo_ += 0.000015f;
    if (sparkPanLfo_ > 1.0f) {
        sparkPanLfo_ -= 1.0f;
    }
    const float pan = std::sin(sparkPanLfo_ * 2.0f * kPi) * 0.35f;

    const float panL = 0.5f * (1.0f - pan);
    const float panR = 0.5f * (1.0f + pan);

    float dryL = inFrame.baseL + inFrame.sparkL * panL;
    float dryR = inFrame.baseR + inFrame.sparkR * panR;

    dryL = processOnePoleLp(dryL, cutoffCurrent_, lpStateL_);
    dryR = processOnePoleLp(dryR, cutoffCurrent_, lpStateR_);

    float wetL = processReverbMono(dryL, combL_, allPassL_);
    float wetR = processReverbMono(dryR, combR_, allPassR_);
    if (!impulseResponse_.empty()) {
        wetL = 0.5f * wetL + 0.5f * processConvolution(dryL, convRingL_, convWriteL_);
        wetR = 0.5f * wetR + 0.5f * processConvolution(dryR, convRingR_, convWriteR_);
    }

    outL = ((1.0f - wetCurrent_) * dryL + wetCurrent_ * wetL) * gainCurrent_;
    outR = ((1.0f - wetCurrent_) * dryR + wetCurrent_ * wetR) * gainCurrent_;
}

float DSPChain::processOnePoleLp(float x, float cutoff, float& z) {
    const float fc = std::clamp(cutoff, 500.0f, 20000.0f);
    const float alpha = 1.0f - std::exp(-2.0f * kPi * fc / sampleRate_);
    z += alpha * (x - z);
    return z;
}

float DSPChain::processReverbMono(float input, std::array<CombFilter, 4>& combs, std::array<AllPassFilter, 2>& allpasses) {
    float accum = 0.0f;

    for (auto& comb : combs) {
        auto& buf = comb.buffer;
        float delayed = buf[comb.index];
        buf[comb.index] = input + delayed * comb.feedback;
        comb.index = (comb.index + 1) % buf.size();
        accum += delayed;
    }

    accum *= 0.25f;

    float y = accum;
    for (auto& ap : allpasses) {
        auto& buf = ap.buffer;
        const float delayed = buf[ap.index];
        const float next = y + delayed * ap.feedback;
        y = delayed - y * ap.feedback;
        buf[ap.index] = next;
        ap.index = (ap.index + 1) % buf.size();
    }

    return y;
}

float DSPChain::processConvolution(float x, std::vector<float>& ring, size_t& writeIndex) {
    if (impulseResponse_.empty() || ring.empty()) {
        return 0.0f;
    }

    ring[writeIndex] = x;

    float y = 0.0f;
    size_t ringIndex = writeIndex;
    for (size_t i = 0; i < impulseResponse_.size(); ++i) {
        y += ring[ringIndex] * impulseResponse_[i];
        ringIndex = (ringIndex == 0) ? ring.size() - 1 : ringIndex - 1;
    }

    writeIndex = (writeIndex + 1) % ring.size();
    return y;
}

} // namespace aqp
