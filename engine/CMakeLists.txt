# Purpose: Build config for real-time DSP engine binary and dependency fetch.
# Backend integration: Produces standalone runtime consumed by API bridge control packets.
cmake_minimum_required(VERSION 3.20)
project(AqademiqPrismEngine LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
  miniaudio
  GIT_REPOSITORY https://github.com/mackron/miniaudio.git
  GIT_TAG 0.11.21
)
FetchContent_MakeAvailable(miniaudio)

add_library(miniaudio STATIC "${miniaudio_SOURCE_DIR}/extras/miniaudio_split/miniaudio.c")
target_include_directories(miniaudio PUBLIC "${miniaudio_SOURCE_DIR}/extras/miniaudio_split")

add_executable(soundscape-engine
    main.cpp
    SoundScapeEngine.cpp
    Scheduler.cpp
    StemManager.cpp
    DSPChain.cpp
)

target_include_directories(soundscape-engine
    PRIVATE
        include
        "${miniaudio_SOURCE_DIR}/extras/miniaudio_split"
)

target_link_libraries(soundscape-engine PRIVATE miniaudio)

if (WIN32)
  target_link_libraries(soundscape-engine PRIVATE ws2_32)
endif()
