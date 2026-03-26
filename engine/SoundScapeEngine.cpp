// Purpose: Runs real-time adaptive sound engine with UDP control bridge input.
// Backend integration: Receives parameter updates from /api bridge and renders continuous audio.
#include "SoundScapeEngine.h"

#include <array>
#include <charconv>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

#include "miniaudio.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace aqp {

namespace {
constexpr int kControlPort = 9009;

float extractValue(std::string_view payload, std::string_view key, float fallback) {
    const std::array<std::string, 2> probes = {
        std::string("\"") + std::string(key) + "\":" ,
        std::string(key) + "="
    };

    for (const auto& probe : probes) {
        const size_t idx = payload.find(probe);
        if (idx == std::string_view::npos) {
            continue;
        }

        const size_t valueStart = idx + probe.size();
        size_t end = valueStart;
        while (end < payload.size()) {
            const char c = payload[end];
            if ((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+') {
                ++end;
            } else {
                break;
            }
        }

        float parsed = fallback;
        const auto view = payload.substr(valueStart, end - valueStart);
        const auto result = std::from_chars(view.data(), view.data() + view.size(), parsed);
        if (result.ec == std::errc()) {
            return parsed;
        }
    }

    return fallback;
}

} // namespace

SoundScapeEngine::SoundScapeEngine()
    : scheduler_(sampleRate_), stems_(sampleRate_), dsp_(sampleRate_) {}

SoundScapeEngine::~SoundScapeEngine() {
    stop();
}

bool SoundScapeEngine::start() {
    if (running_.exchange(true)) {
        return true;
    }

    device_ = new ma_device();

    ma_device_config deviceConfig = ma_device_config_init(ma_device_type_playback);
    deviceConfig.playback.format = ma_format_f32;
    deviceConfig.playback.channels = 2;
    deviceConfig.sampleRate = static_cast<ma_uint32>(sampleRate_);
    deviceConfig.dataCallback = &SoundScapeEngine::dataCallback;
    deviceConfig.pUserData = this;

    if (ma_device_init(nullptr, &deviceConfig, device_) != MA_SUCCESS) {
        std::cerr << "Failed to initialize audio device.\n";
        running_ = false;
        delete device_;
        device_ = nullptr;
        return false;
    }

    sampleRate_ = static_cast<float>(device_->sampleRate);
    scheduler_.setSampleRate(sampleRate_);
    stems_.setSampleRate(sampleRate_);
    dsp_.setSampleRate(sampleRate_);
    if (std::filesystem::exists("ir/default_ir.txt")) {
        dsp_.loadImpulseResponse("ir/default_ir.txt");
    }

    if (ma_device_start(device_) != MA_SUCCESS) {
        std::cerr << "Failed to start audio device.\n";
        ma_device_uninit(device_);
        delete device_;
        device_ = nullptr;
        running_ = false;
        return false;
    }

    controlThread_ = std::thread(&SoundScapeEngine::controlLoop, this);
    return true;
}

void SoundScapeEngine::stop() {
    if (!running_.exchange(false)) {
        return;
    }

    if (controlThread_.joinable()) {
        controlThread_.join();
    }

    if (device_ != nullptr) {
        ma_device_uninit(device_);
        delete device_;
        device_ = nullptr;
    }
}

bool SoundScapeEngine::running() const {
    return running_.load();
}

void SoundScapeEngine::dataCallback(ma_device* device, void* output, const void* /*input*/, unsigned int frameCount) {
    auto* engine = static_cast<SoundScapeEngine*>(device->pUserData);
    if (engine == nullptr) {
        return;
    }
    engine->render(static_cast<float*>(output), frameCount);
}

void SoundScapeEngine::render(float* out, unsigned int frameCount) {
    auto mapped = mapControlToAudio(control_);

    scheduler_.setBpm(mapped.bpm);
    scheduler_.setSparkDensity(mapped.sparkDensity);
    scheduler_.setRhythmicComplexity(mapped.rhythmicComplexity);

    for (unsigned int i = 0; i < frameCount; ++i) {
        const auto events = scheduler_.tick();
        const auto layers = stems_.render(mapped, events);

        float left = 0.0f;
        float right = 0.0f;
        dsp_.process(layers, mapped, left, right);

        out[i * 2] = left;
        out[i * 2 + 1] = right;
    }
}

void SoundScapeEngine::controlLoop() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return;
    }
#endif

    const int sock = static_cast<int>(socket(AF_INET, SOCK_DGRAM, 0));
    if (sock < 0) {
#ifdef _WIN32
        WSACleanup();
#endif
        return;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(kControlPort);

    if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
#ifdef _WIN32
        closesocket(sock);
        WSACleanup();
#else
        close(sock);
#endif
        return;
    }

#ifdef _WIN32
    DWORD timeoutMs = 300;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));
#else
    timeval tv{};
    tv.tv_sec = 0;
    tv.tv_usec = 300000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif

    std::array<char, 512> buffer{};
    while (running_.load()) {
        sockaddr_in from{};
#ifdef _WIN32
        int fromLen = sizeof(from);
        const int received = recvfrom(sock, buffer.data(), static_cast<int>(buffer.size() - 1), 0, reinterpret_cast<sockaddr*>(&from), &fromLen);
#else
        socklen_t fromLen = sizeof(from);
        const int received = recvfrom(sock, buffer.data(), buffer.size() - 1, 0, reinterpret_cast<sockaddr*>(&from), &fromLen);
#endif

        if (received <= 0) {
            continue;
        }

        buffer[received] = '\0';
        parseControlPacket(std::string(buffer.data()));
    }

#ifdef _WIN32
    closesocket(sock);
    WSACleanup();
#else
    close(sock);
#endif
}

void SoundScapeEngine::parseControlPacket(const std::string& payload) {
    control_.energy = extractValue(payload, "energy", control_.energy.load());
    control_.circadian = extractValue(payload, "circadian", control_.circadian.load());
    control_.heartRate = extractValue(payload, "heartRate", control_.heartRate.load());
    control_.weather = extractValue(payload, "weather", control_.weather.load());
    control_.movement = extractValue(payload, "movement", control_.movement.load());
}

} // namespace aqp
