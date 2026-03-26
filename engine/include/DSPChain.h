// Purpose: Post-synthesis DSP chain (low-pass, reverb, gain, panner) with smooth interpolation.
// Backend integration: DSP targets are driven by mapped adaptive parameters from control API.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace aqp {

struct MappedParameters;
struct LayerFrame;

class DSPChain {
public:
    explicit DSPChain(float sampleRate);

    void setSampleRate(float sampleRate);
    bool loadImpulseResponse(const char* filePath);
    void process(const LayerFrame& inFrame, const MappedParameters& params, float& outL, float& outR);

private:
    struct CombFilter {
        std::vector<float> buffer;
        size_t index = 0;
        float feedback = 0.78f;
    };

    struct AllPassFilter {
        std::vector<float> buffer;
        size_t index = 0;
        float feedback = 0.5f;
    };

    float processOnePoleLp(float x, float cutoff, float& z);
    float processReverbMono(float input, std::array<CombFilter, 4>& combs, std::array<AllPassFilter, 2>& allpasses);
    float processConvolution(float x, std::vector<float>& ring, size_t& writeIndex);

    float sampleRate_;

    float lpStateL_ = 0.0f;
    float lpStateR_ = 0.0f;

    std::array<CombFilter, 4> combL_;
    std::array<CombFilter, 4> combR_;
    std::array<AllPassFilter, 2> allPassL_;
    std::array<AllPassFilter, 2> allPassR_;

    float gainCurrent_ = 0.75f;
    float cutoffCurrent_ = 12000.0f;
    float wetCurrent_ = 0.2f;
    float sparkPanLfo_ = 0.0f;

    std::vector<float> impulseResponse_;
    std::vector<float> convRingL_;
    std::vector<float> convRingR_;
    size_t convWriteL_ = 0;
    size_t convWriteR_ = 0;
};

} // namespace aqp
