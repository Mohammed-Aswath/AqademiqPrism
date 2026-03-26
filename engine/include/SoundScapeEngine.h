// Purpose: Owns audio device, scheduler, synthesis layers, DSP chain, and control input thread.
// Backend integration: Receives runtime control payloads via UDP from API bridge.
#pragma once

#include <atomic>
#include <string>
#include <thread>

#include "AudioParameters.h"
#include "DSPChain.h"
#include "Scheduler.h"
#include "StemManager.h"

struct ma_device;

namespace aqp {

class SoundScapeEngine {
public:
    SoundScapeEngine();
    ~SoundScapeEngine();

    bool start();
    void stop();

    bool running() const;

private:
    static void dataCallback(ma_device* device, void* output, const void* input, unsigned int frameCount);

    void render(float* out, unsigned int frameCount);
    void controlLoop();
    void parseControlPacket(const std::string& payload);

    std::atomic<bool> running_{false};

    float sampleRate_ = 48000.0f;

    ControlParameters control_;
    Scheduler scheduler_;
    StemManager stems_;
    DSPChain dsp_;

    ma_device* device_ = nullptr;
    std::thread controlThread_;
};

} // namespace aqp
