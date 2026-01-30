#pragma once

#include <vector>
#include <string>
#include <opus/opus.h>

class AudioCodec {
public:
    AudioCodec(int sample_rate = 24000, int channels = 1);

    ~AudioCodec();

    std::string encode(const std::vector<char>& pcm_data);

    std::vector<char> decode(const std::string& compressed_data);

private:
    OpusEncoder* encoder_;
    OpusDecoder* decoder_;
    int sample_rate_;
    int channels_;
};