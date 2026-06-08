#pragma once
#include "../AudioEffect.h"

#include <algorithm>

class GainEffect : public AudioEffect
{
public:
    explicit GainEffect(float gain) : gainMultiplier_{gain} {}

    // y[n] = g * x[n]
    void process(AudioData &data) override
    {
        if (gainMultiplier_ == 1.f)
            return;
        for (auto &sample : data.samples)
        {
            sample *= gainMultiplier_;
            sample = std::clamp(sample, -1.0f, 1.0f);
        }
    }

private:
    float gainMultiplier_;
};
