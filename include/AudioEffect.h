#pragma once
#include "AudioData.h"

class AudioEffect {
public:
    virtual ~AudioEffect() = default;
    virtual void process(AudioData& data) = 0;
};
