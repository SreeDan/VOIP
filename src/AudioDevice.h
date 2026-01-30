#pragma once

#include <vector>
#include <mutex>
#include <deque>
#include <functional>
#include <string>
#include "miniaudio.h"

class AudioDevice {
public:
    AudioDevice();
    ~AudioDevice();

    // Start capturing mic and playing speakers.
    void start(std::function<void(std::vector<char>)> on_mic_data);
    void stop();

    // Call this when a packet arrives from the network
    void queue_audio(const std::string& data);

private:
    static void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount);

    ma_context context_;
    ma_device device_;
    bool running_ = false;

    // Mic -> Network
    std::function<void(std::vector<char>)> on_mic_data_;

    // Network -> Speakers
    std::mutex buffer_mu_;
    std::deque<char> playback_buffer_;
};
