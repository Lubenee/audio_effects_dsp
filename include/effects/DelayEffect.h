#pragma once
#include "../AudioEffect.h"

#include <vector>
#include <algorithm>

class DelayEffect : public AudioEffect {
public:
    explicit DelayEffect(float delayMs, float feedback) 
        : delayMs_{delayMs}, feedback_{feedback} {}

    // Feedback delay:
    // y[n] = x[n] + feedback * y[n - D]
    void process(AudioData& data) override {
        if (data.samples.empty()) return;

        const uint32_t sampleRate = data.sample_rate;
        const uint16_t channels = data.num_channels;
        const uint32_t delaySamples = static_cast<uint32_t>((delayMs_ / 1000.0f) * sampleRate);

        if (delaySamples == 0) return;
        float feedback = std::clamp(feedback_, 0.0f, 0.99f);
        const size_t totalSamples = data.samples.size();
        const size_t delayOffset = delaySamples * channels;

        for (size_t i = delayOffset; i < totalSamples; ++i) {
            data.samples[i] += data.samples[i - delayOffset] * feedback;
        }

        for (auto& s : data.samples) {
            s = std::clamp(s, -1.0f, 1.0f);
        }
    }

private:
    float delayMs_;
    float feedback_;
};