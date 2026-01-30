#include "AudioCodec.h"
#include <stdexcept>
#include <iostream>
#include <cstring> // Required for std::memcpy

AudioCodec::AudioCodec(int sample_rate, int channels)
    : sample_rate_(sample_rate), channels_(channels), encoder_(nullptr), decoder_(nullptr) {

    int err;

    encoder_ = opus_encoder_create(sample_rate_, channels_, OPUS_APPLICATION_VOIP, &err);
    if (err < 0) {
        throw std::runtime_error("Failed to create Opus encoder: " + std::string(opus_strerror(err)));
    }

    decoder_ = opus_decoder_create(sample_rate_, channels_, &err);
    if (err < 0) {
        opus_encoder_destroy(encoder_);
        throw std::runtime_error("Failed to create Opus decoder: " + std::string(opus_strerror(err)));
    }

    // Set Bitrate lower for voice
    opus_encoder_ctl(encoder_, OPUS_SET_BITRATE(16000));
}

AudioCodec::~AudioCodec() {
    if (encoder_) opus_encoder_destroy(encoder_);
    if (decoder_) opus_decoder_destroy(decoder_);
}

std::string AudioCodec::encode(const std::vector<char>& pcm_data) {
    if (pcm_data.empty()) return "";

    // Opus requires 16-bit input.
    // Frame size logic: 24kHz * 20ms = 480 samples
    int frame_size = pcm_data.size() / 2;

    std::vector<unsigned char> compressed_buffer(4000);

    int bytes_written = opus_encode(
        encoder_,
        reinterpret_cast<const opus_int16*>(pcm_data.data()),
        frame_size,
        compressed_buffer.data(),
        compressed_buffer.size()
    );

    if (bytes_written < 0) {
        std::cerr << "[Codec] Encode error: " << opus_strerror(bytes_written) << "\n";
        return "";
    }

    return std::string(compressed_buffer.begin(), compressed_buffer.begin() + bytes_written);
}

std::vector<char> AudioCodec::decode(const std::string& compressed_data) {
    if (compressed_data.empty()) return {};

    // Max frame size usually needed for 120ms of audio (safety buffer)
    int max_frame_size = 5760;
    std::vector<opus_int16> pcm_buffer(max_frame_size);

    int samples = opus_decode(
        decoder_,
        reinterpret_cast<const unsigned char*>(compressed_data.data()),
        compressed_data.size(),
        pcm_buffer.data(),
        max_frame_size,
        0
    );

    if (samples < 0) {
        std::cerr << "[Codec] Decode error: " << opus_strerror(samples) << "\n";
        return {};
    }

    // Convert back to char vector (2 bytes per sample)
    std::vector<char> output_bytes(samples * 2);
    std::memcpy(output_bytes.data(), pcm_buffer.data(), samples * 2);

    return output_bytes;
}