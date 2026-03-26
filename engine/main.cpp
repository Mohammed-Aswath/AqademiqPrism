// Purpose: Entry point to start the generative soundscape engine runtime.
// Backend integration: Exposes UDP control surface consumed by API bridge process.
#include <chrono>
#include <iostream>
#include <thread>

#include "SoundScapeEngine.h"

int main() {
    aqp::SoundScapeEngine engine;
    if (!engine.start()) {
        std::cerr << "SoundScapeEngine failed to start.\n";
        return 1;
    }

    std::cout << "SoundScapeEngine running. UDP control on port 9009. Press Ctrl+C to exit.\n";

    while (engine.running()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    return 0;
}
