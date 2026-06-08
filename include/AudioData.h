#pragma once
#include <vector>

// DTO for in-memory audio
struct AudioData {
    std::vector<float> samples;
    uint32_t sample_rate = 44100;
    uint16_t num_channels = 2;
    uint16_t audio_format = 1; // PCM
};
