#include "AudioDevice.h"
#include <iostream>

// 24kHz is a good balance for Voice over UDP
const int SAMPLE_RATE = 24000;
const int CHANNELS = 1;

AudioDevice::AudioDevice() {
    if (ma_context_init(NULL, 0, NULL, &context_) != MA_SUCCESS) {
        throw std::runtime_error("Failed to init audio context");
    }
}

AudioDevice::~AudioDevice() {
    stop();
    ma_context_uninit(&context_);
}

void AudioDevice::start(std::function<void(std::vector<char>)> on_mic_data) {
    on_mic_data_ = on_mic_data;

    ma_device_config config = ma_device_config_init(ma_device_type_duplex);
    config.capture.pDeviceID  = NULL;
    config.capture.format     = ma_format_s16;
    config.capture.channels   = CHANNELS;
    config.sampleRate         = SAMPLE_RATE;
    config.periodSizeInFrames = SAMPLE_RATE / 50; // ~20ms latency

    config.playback.pDeviceID = NULL;
    config.playback.format    = ma_format_s16;
    config.playback.channels  = CHANNELS;
    config.sampleRate         = SAMPLE_RATE;

    config.dataCallback       = data_callback;
    config.pUserData          = this;

    if (ma_device_init(&context_, &config, &device_) != MA_SUCCESS) {
        throw std::runtime_error("Failed to init audio device");
    }

    if (ma_device_start(&device_) != MA_SUCCESS) {
        throw std::runtime_error("Failed to start audio device");
    }
    running_ = true;
}

void AudioDevice::stop() {
    if (running_) {
        ma_device_uninit(&device_);
        running_ = false;
    }
}

void AudioDevice::data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount) {
    auto* self = static_cast<AudioDevice*>(pDevice->pUserData);
    if (!self) return;

    // capture (Mic -> Network)
    if (self->on_mic_data_ && pInput) {
        const char* input_bytes = static_cast<const char*>(pInput);
        size_t byte_count = frameCount * CHANNELS * sizeof(int16_t);

        std::vector<char> packet(input_bytes, input_bytes + byte_count);
        self->on_mic_data_(std::move(packet));
    }

    // playback (Network -> Speakers)
    if (pOutput) {
        int16_t* out_samples = static_cast<int16_t*>(pOutput);
        std::lock_guard<std::mutex> lock(self->buffer_mu_);

        for (ma_uint32 i = 0; i < frameCount; ++i) {
            if (self->playback_buffer_.size() >= sizeof(int16_t)) {
                char low = self->playback_buffer_.front(); self->playback_buffer_.pop_front();
                char high = self->playback_buffer_.front(); self->playback_buffer_.pop_front();
                out_samples[i] = (int16_t)((uint8_t)low | ((uint8_t)high << 8));
            } else {
                out_samples[i] = 0;
            }
        }
    }
}

void AudioDevice::queue_audio(const std::string& data) {
    std::lock_guard<std::mutex> lock(buffer_mu_);
    // Jitter buffer cap: 1 second
    if (playback_buffer_.size() > SAMPLE_RATE * 2) playback_buffer_.clear();
    for (char c : data) playback_buffer_.push_back(c);
}